import 'package:circuit_solver_proto/circuit_solver_proto.dart';
import 'package:ffi_bridge/ffi_bridge.dart';
import 'package:ffi_bridge/src/circuit_solver_ffi.dart';
import 'package:test/test.dart';

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

/// Returns true if [actual] is within [relativeTolerance] of [expected].
///
/// Falls back to absolute tolerance when [expected] is zero to avoid
/// division by zero.
bool isWithinRelativeTolerance(
  double expected,
  double actual, {
  double relativeTolerance = 1e-4,
}) {
  if (expected == 0.0) {
    return actual.abs() <= relativeTolerance;
  }
  return ((actual - expected) / expected).abs() <= relativeTolerance;
}

const int v0Id = 0;
const int v1Id = 1;
const int v2Id = 2;
const int vsId = 0;
const int r1Id = 1;
const int r2Id = 2;

/// Builds an unsolved 5 V source + 2 Ω + 3 Ω series circuit protobuf message.
///
/// Topology:
///   V0 (ground, 0 V) --[VS 5 V]--> V1 --[R 2 Ω]--> V2 --[R 3 Ω]--> V0
///
/// Expected solution: V0=0, V1=5, V2=3, all branch currents = 1 A.
CircuitGraphMessage buildSeriesCircuit() {
  return CircuitGraphMessage(
    vertices: [
      CircuitGraphMessage_Vertex(
        id: v0Id,
        voltage: 0,
        outgoing: [
          CircuitGraphMessage_Edge(
            id: vsId,
            toId: v1Id,
            voltageSource: CircuitGraphMessage_Edge_VoltageSource(voltage: 5),
          ),
        ],
      ),
      CircuitGraphMessage_Vertex(
        id: v1Id,
        outgoing: [
          CircuitGraphMessage_Edge(
            id: r1Id,
            toId: v2Id,
            resistor: CircuitGraphMessage_Edge_Resistor(resistance: 2),
          ),
        ],
      ),
      CircuitGraphMessage_Vertex(
        id: v2Id,
        outgoing: [
          CircuitGraphMessage_Edge(
            id: r2Id,
            toId: v0Id,
            resistor: CircuitGraphMessage_Edge_Resistor(resistance: 3),
          ),
        ],
      ),
    ],
  );
}

/// A circuit with an edge to a vertex that does not exist, which the native
/// solver rejects with [circuitsolver_error_t.CIRCUITSOLVER_ERROR_INVALID_INPUT].
CircuitGraphMessage buildInvalidCircuit() {
  return CircuitGraphMessage(
    vertices: [
      CircuitGraphMessage_Vertex(
        id: v0Id,
        voltage: 0,
        outgoing: [
          CircuitGraphMessage_Edge(
            id: vsId,
            toId: 42,
            voltageSource: CircuitGraphMessage_Edge_VoltageSource(voltage: 5),
          ),
        ],
      ),
    ],
  );
}

/// Returns the vertex with [id] in [graph].
CircuitGraphMessage_Vertex vertex(CircuitGraphMessage graph, int id) =>
    graph.vertices.singleWhere((v) => v.id == id);

/// Returns the edge with [id] in [graph].
CircuitGraphMessage_Edge edge(CircuitGraphMessage graph, int id) =>
    graph.vertices.expand((v) => v.outgoing).singleWhere((e) => e.id == id);

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

void main() {
  group('solveCircuitSync (synchronous FFI)', () {
    test('solves a basic series circuit', () {
      final result = CircuitGraphMessage.fromBuffer(
        solveCircuitSync(buildSeriesCircuit().writeToBuffer()),
      );

      expect(
        isWithinRelativeTolerance(0, vertex(result, v0Id).voltage),
        isTrue,
        reason: 'V0 (ground) should be 0 V',
      );
      expect(
        isWithinRelativeTolerance(5, vertex(result, v1Id).voltage),
        isTrue,
        reason: 'V1 should be 5 V',
      );
      expect(
        isWithinRelativeTolerance(3, vertex(result, v2Id).voltage),
        isTrue,
        reason: 'V2 should be 3 V',
      );
      expect(
        isWithinRelativeTolerance(1, edge(result, vsId).current),
        isTrue,
        reason: 'Voltage source current should be 1 A',
      );
      expect(
        isWithinRelativeTolerance(1, edge(result, r1Id).current),
        isTrue,
        reason: 'R1 current should be 1 A',
      );
      expect(
        isWithinRelativeTolerance(1, edge(result, r2Id).current),
        isTrue,
        reason: 'R2 current should be 1 A',
      );
    });

    test('throws CircuitSolverException for malformed input', () {
      expect(
        () => solveCircuitSync(buildInvalidCircuit().writeToBuffer()),
        throwsA(
          isA<CircuitSolverException>().having(
            (e) => e.code,
            'code',
            circuitsolver_error_t.CIRCUITSOLVER_ERROR_INVALID_INPUT,
          ),
        ),
      );
    });
  });

  group('solveCircuit (async isolate API)', () {
    test('solves a basic series circuit', () async {
      final result = await solveCircuit(buildSeriesCircuit());

      expect(
        isWithinRelativeTolerance(5, vertex(result, v1Id).voltage),
        isTrue,
        reason: 'V1 should be 5 V',
      );
      expect(
        isWithinRelativeTolerance(3, vertex(result, v2Id).voltage),
        isTrue,
        reason: 'V2 should be 3 V',
      );
      expect(
        isWithinRelativeTolerance(1, edge(result, r1Id).current),
        isTrue,
        reason: 'R1 current should be 1 A',
      );
    });

    test('propagates CircuitSolverException from the helper isolate', () {
      expect(
        solveCircuit(buildInvalidCircuit()),
        throwsA(isA<CircuitSolverException>()),
      );
    });
  });
}
