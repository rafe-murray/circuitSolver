import 'package:circuit_solver_proto/circuit_solver_proto.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:frontend/data/model/circuit_models.dart';
import 'package:frontend/data/repositories/circuit_repository_local.dart';
import 'package:frontend/data/services/local/local_solver_service.dart';
import 'package:frontend/data/services/local/local_storage_service.dart';
import 'package:frontend/utils/exceptions.dart';
import 'package:frontend/utils/result.dart';
import 'package:mocktail/mocktail.dart';
import 'package:uuid/uuid.dart';

class _MockLocalSolverService extends Mock implements LocalSolverService {}

class _MockLocalStorageService extends Mock implements LocalStorageService {}

CircuitGraphMessage_Vertex _vertexById(CircuitGraphMessage graph, int id) =>
    graph.vertices.singleWhere((vertex) => vertex.id == id);

/// The vertices of the series circuit built in the tests below, found by
/// following its edges from the reference vertex
({
  CircuitGraphMessage_Vertex ref,
  CircuitGraphMessage_Vertex v1,
  CircuitGraphMessage_Vertex v2,
})
_seriesVertices(CircuitGraphMessage graph) {
  final ref = graph.vertices.singleWhere((vertex) => vertex.hasVoltage());
  final v1 = _vertexById(graph, ref.outgoing.single.toId);
  final v2 = _vertexById(graph, v1.outgoing.single.toId);
  return (ref: ref, v1: v1, v2: v2);
}

void main() {
  setUpAll(() {
    registerFallbackValue(CircuitGraphMessage());
  });

  group('CircuitRepositoryLocal.solveCircuit', () {
    late _MockLocalSolverService solverService;
    late _MockLocalStorageService storageService;
    late CircuitRepositoryLocal repository;

    setUp(() {
      solverService = _MockLocalSolverService();
      storageService = _MockLocalStorageService();
      repository = CircuitRepositoryLocal(
        localSolverService: solverService,
        localStorageService: storageService,
      );
    });

    /// Series circuit: ref (0 V) --[VS 5 V]--> v1 --[R 2 Ω]--> v2 --[R 3 Ω]--> ref
    /// Expected solution: v1 = 5 V, v2 = 3 V, every branch current = 1 A.
    final uuid = Uuid();
    const refId = EndpointId(0);
    const v1Id = EndpointId(1);
    const v2Id = EndpointId(2);
    const vsId = ComponentId(0);
    const r1Id = ComponentId(1);
    const r2Id = ComponentId(2);

    CircuitModel buildCircuit() {
      return CircuitModel(
        id: uuid.v7obj(),
        name: 'series',
        wires: [],
        endpoints: {
          refId: EndpointModel(
            pos: const Offset(1, 0),
            id: refId,
            voltage: const Voltage(volts: 0),
          ),
          v1Id: EndpointModel(pos: const Offset(0, 1), id: v1Id),
          v2Id: EndpointModel(pos: const Offset(0, -1), id: v2Id),
        },
        components: [
          ComponentModel(
            id: vsId,
            fromId: refId,
            toId: v1Id,
            branch: const VoltageSource(voltage: Voltage(volts: 5)),
          ),
          ComponentModel(
            id: r1Id,
            fromId: v1Id,
            toId: v2Id,
            branch: Resistor(resistance: const Resistance(ohms: 2)),
          ),
          ComponentModel(
            id: r2Id,
            fromId: v2Id,
            toId: refId,
            branch: Resistor(resistance: const Resistance(ohms: 3)),
          ),
        ],
      );
    }

    test(
      'translates the CircuitModel to a CircuitGraphMessage for the solver',
      () async {
        when(() => solverService.solve(any())).thenAnswer(
          (invocation) async => Result.ok(
            invocation.positionalArguments.first as CircuitGraphMessage,
          ),
        );

        await repository.solveCircuit(buildCircuit());

        final sent =
            verify(() => solverService.solve(captureAny())).captured.single
                as CircuitGraphMessage;

        expect(sent.vertices, hasLength(3));
        final (:ref, :v1, :v2) = _seriesVertices(sent);
        // Only the reference endpoint carries a known voltage before solving.
        expect(ref.voltage, 0);
        expect(v1.hasVoltage(), isFalse);
        expect(v2.hasVoltage(), isFalse);

        final vs = ref.outgoing.single;
        final r1 = v1.outgoing.single;
        final r2 = v2.outgoing.single;
        expect(vs.voltageSource.voltage, 5);
        expect(r1.resistor.resistance, 2);
        expect(r2.resistor.resistance, 3);
        expect(r2.toId, ref.id);
        expect([vs.id, r1.id, r2.id], [vsId.value, r1Id.value, r2Id.value]);
      },
    );

    test(
      'maps the solved CircuitGraphMessage back onto the CircuitModel',
      () async {
        when(() => solverService.solve(any())).thenAnswer((invocation) async {
          final graph =
              invocation.positionalArguments.first as CircuitGraphMessage;
          final solved = graph.deepCopy();
          final (:ref, :v1, :v2) = _seriesVertices(solved);
          ref.voltage = 0;
          v1.voltage = 5;
          v2.voltage = 3;
          for (final vertex in solved.vertices) {
            for (final edge in vertex.outgoing) {
              edge.current = 1;
            }
          }
          return Result.ok(solved);
        });

        final result = await repository.solveCircuit(buildCircuit());

        final circuit = switch (result) {
          Ok<CircuitModel>() => result.value,
          Error<CircuitModel>() => fail('expected Ok, got ${result.error}'),
        };

        const rtol = 1e-9;
        expect(
          circuit.endpoints[refId]!.voltage!.volts,
          moreOrLessEquals(0, epsilon: rtol),
        );
        expect(
          circuit.endpoints[v1Id]!.voltage!.volts,
          moreOrLessEquals(5, epsilon: rtol),
        );
        expect(
          circuit.endpoints[v2Id]!.voltage!.volts,
          moreOrLessEquals(3, epsilon: rtol),
        );

        for (final component in circuit.components) {
          expect(component.current!.amps, moreOrLessEquals(1, epsilon: rtol));
        }
        // Branch definitions are preserved through the round trip.
        expect(
          circuit.components.firstWhere((c) => c.id == vsId).branch,
          isA<VoltageSource>(),
        );
        expect(
          circuit.components.firstWhere((c) => c.id == r1Id).branch,
          isA<Resistor>(),
        );
      },
    );

    test('maps currents back onto parallel components by edge id', () async {
      const rAId = ComponentId(3);
      const rBId = ComponentId(4);
      // ref (0 V) --[VS 6 V]--> v1, with 2 Ω and 3 Ω resistors from v1 to ref
      final circuit = CircuitModel(
        id: uuid.v7obj(),
        name: 'parallel',
        wires: [],
        endpoints: {
          refId: EndpointModel(
            pos: const Offset(1, 0),
            id: refId,
            voltage: const Voltage(volts: 0),
          ),
          v1Id: EndpointModel(pos: const Offset(0, 1), id: v1Id),
        },
        components: [
          ComponentModel(
            id: vsId,
            fromId: refId,
            toId: v1Id,
            branch: const VoltageSource(voltage: Voltage(volts: 6)),
          ),
          ComponentModel(
            id: rAId,
            fromId: v1Id,
            toId: refId,
            branch: Resistor(resistance: const Resistance(ohms: 2)),
          ),
          ComponentModel(
            id: rBId,
            fromId: v1Id,
            toId: refId,
            branch: Resistor(resistance: const Resistance(ohms: 3)),
          ),
        ],
      );
      when(() => solverService.solve(any())).thenAnswer((invocation) async {
        final solved =
            (invocation.positionalArguments.first as CircuitGraphMessage)
                .deepCopy();
        for (final vertex in solved.vertices) {
          for (final edge in vertex.outgoing) {
            if (edge.hasResistor()) {
              edge.current = 6 / edge.resistor.resistance;
            }
          }
        }
        // Reverse the edges so the result cannot be matched up by position
        for (final vertex in solved.vertices) {
          final reversed = vertex.outgoing.reversed.toList();
          vertex.outgoing
            ..clear()
            ..addAll(reversed);
        }
        return Result.ok(solved);
      });

      final result = await repository.solveCircuit(circuit);

      final solved = switch (result) {
        Ok<CircuitModel>() => result.value,
        Error<CircuitModel>() => fail('expected Ok, got ${result.error}'),
      };
      final rA = solved.components.firstWhere((c) => c.id == rAId);
      final rB = solved.components.firstWhere((c) => c.id == rBId);
      expect(rA.current!.amps, moreOrLessEquals(3, epsilon: 1e-9));
      expect(rB.current!.amps, moreOrLessEquals(2, epsilon: 1e-9));
    });

    test('propagates a solver error unchanged', () async {
      final failure = NotFoundException('unsolvable');
      when(
        () => solverService.solve(any()),
      ).thenAnswer((_) async => Result.error(failure));

      final result = await repository.solveCircuit(buildCircuit());

      expect(result, isA<Error<CircuitModel>>());
      expect((result as Error<CircuitModel>).error, same(failure));
    });
  });
}
