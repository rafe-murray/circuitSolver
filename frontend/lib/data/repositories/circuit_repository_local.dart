import 'package:circuit_solver_proto/circuit_solver_proto.dart';
import 'package:frontend/data/model/circuit_models.dart';
import 'package:frontend/data/repositories/circuit_repository.dart';
import 'package:frontend/data/services/local/local_solver_service.dart';
import 'package:frontend/data/services/local/local_storage_service.dart';
import 'package:frontend/data/services/local/model/circuit_local_storage_model.dart';
import 'package:frontend/utils/exceptions.dart';
import 'package:frontend/utils/result.dart';
import 'package:uuid/uuid_value.dart';

class CircuitRepositoryLocal implements CircuitRepository {
  CircuitRepositoryLocal({
    required LocalSolverService localSolverService,
    required LocalStorageService localStorageService,
  }) : _localSolverService = localSolverService,
       _localStorageService = localStorageService;
  final LocalSolverService _localSolverService;
  final LocalStorageService _localStorageService;

  @override
  Future<Result<CircuitModel>> solveCircuit(CircuitModel circuit) async {
    final vertexIds = _VertexIds(circuit);
    return (await _localSolverService.solve(
      circuit.toCircuitGraph(vertexIds),
    )).transform(
      (circuitGraphMessage) =>
          circuit.copyWithGraph(circuitGraphMessage, vertexIds),
    );
  }

  @override
  Future<Result<List<CircuitModel>>> getAllCircuits() async {
    return (await _localStorageService.getCircuits()).transform(
      (localStorageCircuitList) => localStorageCircuitList
          .map((localStorageCircuit) => localStorageCircuit.circuit)
          .toList(),
    );
  }

  @override
  Future<Result<CircuitModel>> getCircuit(UuidValue id) async {
    return (await _localStorageService.getCircuit(id)).transform(
      (circuitLocalStorageModel) => circuitLocalStorageModel.circuit,
    );
  }

  @override
  Future<Result<void>> saveCircuit(CircuitModel circuit) async {
    final oldCircuit = await _localStorageService.getCircuit(circuit.id);
    switch (oldCircuit) {
      case Ok<CircuitLocalStorageModel>():
        return await _localStorageService.putCircuit(
          CircuitLocalStorageModel(
            id: circuit.id,
            name: circuit.name ?? "",
            created: oldCircuit.value.created,
            modified: DateTime.now(),
            circuit: circuit,
          ),
        );
      case Error<CircuitLocalStorageModel>():
        if (oldCircuit.error is NotFoundException) {
          return await _localStorageService.putCircuit(
            CircuitLocalStorageModel(
              id: circuit.id,
              name: circuit.name ?? "",
              created: DateTime.now(),
              modified: DateTime.now(),
              circuit: circuit,
            ),
          );
        }
        return Result.error(oldCircuit.error);
    }
  }

  @override
  Future<Result<void>> patchCircuit(PatchCircuitModel circuit) async {
    final oldCircuitResult = await _localStorageService.getCircuit(circuit.id);
    if (oldCircuitResult is Error) {
      return oldCircuitResult;
    }
    final oldCircuitLocalStorageModel = oldCircuitResult.valueOrThrow();
    final oldCircuit = oldCircuitLocalStorageModel.circuit;
    final endpointsPatch = circuit.endpoints;
    final Map<EndpointId, EndpointModel>? newEndpoints;
    switch (endpointsPatch) {
      case Add():
        oldCircuit.endpoints.addEntries(
          endpointsPatch.value.map((record) => MapEntry(record.$1, record.$2)),
        );
        newEndpoints = oldCircuit.endpoints;
        break;
      case Remove():
        oldCircuit.endpoints.remove(endpointsPatch.position);
        newEndpoints = oldCircuit.endpoints;
        break;
      case Change():
        oldCircuit.endpoints[endpointsPatch.position] = endpointsPatch.value;
        newEndpoints = oldCircuit.endpoints;
        break;
      case Replace():
        newEndpoints = Map.fromEntries(
          endpointsPatch.values.map((record) => MapEntry(record.$1, record.$2)),
        );
        break;
      case null:
        newEndpoints = null;
        break;
    }

    final componentsPatch = circuit.components;
    final List<ComponentModel>? newComponents;
    switch (componentsPatch) {
      case null:
        newComponents = oldCircuit.components;
      case Add<int, ComponentModel>():
        oldCircuit.components.addAll(
          componentsPatch.value.map((record) => record.$2),
        );
        newComponents = oldCircuit.components;
      case Remove<int, ComponentModel>():
        oldCircuit.components.removeAt(componentsPatch.position);
        newComponents = oldCircuit.components;
      case Change<int, ComponentModel>():
        oldCircuit.components[componentsPatch.position] = componentsPatch.value;
        newComponents = oldCircuit.components;
      case Replace<int, ComponentModel>():
        newComponents = componentsPatch.values
            .map((record) => record.$2)
            .toList();
    }

    final wiresPatch = circuit.wires;
    final List<WireModel>? newWires;
    switch (wiresPatch) {
      case null:
        newWires = oldCircuit.wires;
      case Add<int, WireModel>():
        oldCircuit.wires.addAll(wiresPatch.value.map((record) => record.$2));
        newWires = oldCircuit.wires;
      case Remove<int, WireModel>():
        oldCircuit.wires.removeAt(wiresPatch.position);
        newWires = oldCircuit.wires;
      case Change<int, WireModel>():
        oldCircuit.wires[wiresPatch.position] = wiresPatch.value;
        newWires = oldCircuit.wires;
      case Replace<int, WireModel>():
        newWires = wiresPatch.values.map((record) => record.$2).toList();
    }

    final newCircuitLocalStorageModel = oldCircuitLocalStorageModel.copyWith(
      modified: DateTime.now(),
      circuit: oldCircuit.copyWith(
        name: circuit.name ?? oldCircuit.name,
        endpoints: newEndpoints,
        components: newComponents,
        wires: newWires,
      ),
    );
    return await _localStorageService.putCircuit(newCircuitLocalStorageModel);
  }

  @override
  Future<Result<void>> deleteCircuit(UuidValue id) async {
    return await _localStorageService.deleteCircuit(id);
  }
}

/// Maps the endpoints of a [CircuitModel] to the vertex ids used by
/// [CircuitGraphMessage].
///
/// Endpoints joined by a wire are merged into a single vertex. Components need
/// no mapping since their [ComponentId] is used as the edge id.
class _VertexIds {
  _VertexIds(CircuitModel circuit) {
    for (WireModel wire in circuit.wires) {
      final vertexId = _nextVertexId++;
      _vertexIds[wire.endpoint1Id] = vertexId;
      _vertexIds[wire.endpoint2Id] = vertexId;
    }
  }

  final Map<EndpointId, int> _vertexIds = {};
  int _nextVertexId = 0;

  /// The vertex id for [endpointId], assigning a new one if needed
  int vertexId(EndpointId endpointId) =>
      _vertexIds.putIfAbsent(endpointId, () => _nextVertexId++);

  /// The vertex id for [endpointId], or null if it was never assigned one
  int? existingVertexId(EndpointId endpointId) => _vertexIds[endpointId];
}

extension on EndpointModel {
  CircuitGraphMessage_Vertex toVertex(int vertexId) {
    return CircuitGraphMessage_Vertex(id: vertexId, voltage: voltage?.volts);
  }

  EndpointModel copyWithVertex(CircuitGraphMessage_Vertex vertex) {
    return copyWith(voltage: Voltage(volts: vertex.voltage));
  }
}

extension on ComponentModel {
  CircuitGraphMessage_Edge toEdge({required int toId}) {
    final edge = CircuitGraphMessage_Edge(
      id: id.value,
      toId: toId,
      current: current?.amps,
    );
    final currentBranch = branch;
    switch (currentBranch) {
      case CurrentSource():
        edge.currentSource = CircuitGraphMessage_Edge_CurrentSource(
          voltage: currentBranch.voltage?.volts,
        );
      case IdealDiode():
        edge.idealDiode = CircuitGraphMessage_Edge_IdealDiode(
          voltage: currentBranch.voltage?.volts,
        );
      case RealDiode():
        edge.realDiode = CircuitGraphMessage_Edge_RealDiode(
          i0: currentBranch.i0?.amps,
          vt: currentBranch.vt?.volts,
          n: currentBranch.n,
        );
      case Resistor():
        edge.resistor = CircuitGraphMessage_Edge_Resistor(
          resistance: currentBranch.resistance?.ohms,
        );
      case VoltageSource():
        edge.voltageSource = CircuitGraphMessage_Edge_VoltageSource(
          voltage: currentBranch.voltage?.volts,
        );
      case ZenerDiode():
        edge.zenerDiode = CircuitGraphMessage_Edge_ZenerDiode(
          vzt: currentBranch.vzt?.volts,
          rzt: currentBranch.rzt?.ohms,
          izt: currentBranch.izt?.amps,
        );
    }
    return edge;
  }

  // We need vertices to correct the endpointModel's voltage
  ComponentModel copyWithEdge(CircuitGraphMessage_Edge edge) {
    BranchModel branch;
    switch (edge.whichSpecificBranch()) {
      case CircuitGraphMessage_Edge_SpecificBranch.currentSource:
        branch = CurrentSource(
          voltage: Voltage(volts: edge.currentSource.voltage),
        );
      case CircuitGraphMessage_Edge_SpecificBranch.idealDiode:
        branch = IdealDiode(voltage: Voltage(volts: edge.idealDiode.voltage));
      case CircuitGraphMessage_Edge_SpecificBranch.realDiode:
        branch = RealDiode(
          i0: Current(a: edge.realDiode.i0),
          vt: Voltage(volts: edge.realDiode.vt),
          n: edge.realDiode.n,
        );
      case CircuitGraphMessage_Edge_SpecificBranch.resistor:
        branch = Resistor(
          resistance: Resistance(ohms: edge.resistor.resistance),
        );
      case CircuitGraphMessage_Edge_SpecificBranch.voltageSource:
        branch = VoltageSource(
          voltage: Voltage(volts: edge.voltageSource.voltage),
        );
      case CircuitGraphMessage_Edge_SpecificBranch.zenerDiode:
        branch = ZenerDiode(
          vzt: Voltage(volts: edge.zenerDiode.vzt),
          izt: Current(a: edge.zenerDiode.izt),
          rzt: Resistance(ohms: edge.zenerDiode.rzt),
        );
      case CircuitGraphMessage_Edge_SpecificBranch.notSet:
        throw StateError("No branch type set for edge");
    }
    return copyWith(
      branch: branch,
      current: Current(a: edge.current),
    );
  }
}

extension on CircuitModel {
  // TODO: check if this needs validation
  CircuitGraphMessage toCircuitGraph(_VertexIds vertexIds) {
    final Map<int, CircuitGraphMessage_Vertex> vertices = {};
    CircuitGraphMessage_Vertex addVertex(EndpointId endpointId) {
      final endpoint = endpoints[endpointId]!;
      final vertexId = vertexIds.vertexId(endpointId);
      final vertex = vertices.putIfAbsent(
        vertexId,
        () => endpoint.toVertex(vertexId),
      );
      // Endpoints merged by a wire share a vertex, so take the voltage from
      // whichever one has it
      if (!vertex.hasVoltage() && endpoint.voltage != null) {
        vertex.voltage = endpoint.voltage!.volts;
      }
      return vertex;
    }

    for (ComponentModel component in components) {
      final fromVertex = addVertex(component.fromId);
      final toVertex = addVertex(component.toId);
      fromVertex.outgoing.add(component.toEdge(toId: toVertex.id));
    }

    return CircuitGraphMessage(vertices: vertices.values);
  }

  CircuitModel copyWithGraph(
    CircuitGraphMessage circuitGraph,
    _VertexIds vertexIds,
  ) {
    final verticesById = {
      for (final vertex in circuitGraph.vertices) vertex.id: vertex,
    };
    final edgesById = {
      for (final vertex in circuitGraph.vertices)
        for (final edge in vertex.outgoing) edge.id: edge,
    };

    final Map<EndpointId, EndpointModel> newEndpoints = {};
    for (MapEntry<EndpointId, EndpointModel> endpointMapEntry
        in endpoints.entries) {
      final vertexId = vertexIds.existingVertexId(endpointMapEntry.key);
      final vertex = vertexId == null ? null : verticesById[vertexId];
      final EndpointModel newEndpoint;
      if (vertex == null) {
        newEndpoint = endpointMapEntry.value;
      } else {
        newEndpoint = endpointMapEntry.value.copyWithVertex(vertex);
      }
      newEndpoints[endpointMapEntry.key] = newEndpoint;
    }

    final newComponents = <ComponentModel>[];
    for (ComponentModel component in components) {
      final edge = edgesById[component.id.value];
      if (edge == null) {
        newComponents.add(component);
      } else {
        newComponents.add(component.copyWithEdge(edge));
      }
    }
    return copyWith(endpoints: newEndpoints, components: newComponents);
  }
}
