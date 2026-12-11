import 'package:circuit_solver_proto/circuit_solver_proto.dart';
import 'package:frontend/data/model/circuit_models.dart';
import 'package:frontend/data/repositories/circuit_repository.dart';
import 'package:frontend/data/services/local/local_solver_service.dart';
import 'package:frontend/data/services/local/local_storage_service.dart';
import 'package:frontend/data/services/local/model/circuit_local_storage_model.dart';
import 'package:frontend/utils/exceptions.dart';
import 'package:frontend/utils/result.dart';
import 'package:uuid/uuid.dart';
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
    final graphIds = _GraphIds(circuit);
    return (await _localSolverService.solve(
      circuit.toCircuitGraph(graphIds),
    )).transform(
      (circuitGraphMessage) =>
          circuit.copyWithGraph(circuitGraphMessage, graphIds),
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
    final Map<UuidValue, EndpointModel>? newEndpoints;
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

/// Maps the UUIDs used by [CircuitModel] to the int32 ids used by
/// [CircuitGraphMessage].
class _GraphIds {
  _GraphIds(CircuitModel circuit) {
    for (WireModel wire in circuit.wires) {
      _removedToReplacementVertexIds[wire.endpoint1Id] = wire.id;
      _removedToReplacementVertexIds[wire.endpoint2Id] = wire.id;
    }
    for (final (index, component) in circuit.components.indexed) {
      _edgeIds[component.id] = index;
    }
  }

  /// Endpoints joined by a wire are merged into a single vertex, identified
  /// by the wire's id
  final Map<UuidValue, UuidValue> _removedToReplacementVertexIds = {};
  final Map<UuidValue, int> _vertexIds = {};
  final Map<UuidValue, int> _edgeIds = {};

  /// The id of the wire that replaces [endpointId], or [endpointId] if it is
  /// not connected to a wire
  UuidValue replacementVertexId(UuidValue endpointId) =>
      _removedToReplacementVertexIds[endpointId] ?? endpointId;

  /// The vertex id for [endpointId], assigning a new one if needed
  int vertexId(UuidValue endpointId) => _vertexIds.putIfAbsent(
    replacementVertexId(endpointId),
    () => _vertexIds.length,
  );

  /// The vertex id for [endpointId], or null if it was never assigned one
  int? existingVertexId(UuidValue endpointId) =>
      _vertexIds[replacementVertexId(endpointId)];

  /// The edge id for the component with [componentId]
  int edgeId(UuidValue componentId) => _edgeIds[componentId]!;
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
  CircuitGraphMessage_Edge toEdge({required int edgeId, required int toId}) {
    final edge = CircuitGraphMessage_Edge(
      id: edgeId,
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
  CircuitGraphMessage toCircuitGraph(_GraphIds graphIds) {
    final Map<int, CircuitGraphMessage_Vertex> vertices = {};
    CircuitGraphMessage_Vertex addVertex(UuidValue endpointId) {
      final endpoint = endpoints[endpointId]!;
      final vertex = vertices.putIfAbsent(
        graphIds.vertexId(endpointId),
        () => endpoint.toVertex(graphIds.vertexId(endpointId)),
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
      fromVertex.outgoing.add(
        component.toEdge(
          edgeId: graphIds.edgeId(component.id),
          toId: toVertex.id,
        ),
      );
    }

    return CircuitGraphMessage(vertices: vertices.values);
  }

  CircuitModel copyWithGraph(
    CircuitGraphMessage circuitGraph,
    _GraphIds graphIds,
  ) {
    final verticesById = {
      for (final vertex in circuitGraph.vertices) vertex.id: vertex,
    };
    final edgesById = {
      for (final vertex in circuitGraph.vertices)
        for (final edge in vertex.outgoing) edge.id: edge,
    };

    final Map<UuidValue, EndpointModel> newEndpoints = {};
    for (MapEntry<UuidValue, EndpointModel> endpointMapEntry
        in endpoints.entries) {
      final vertexId = graphIds.existingVertexId(endpointMapEntry.key);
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
      // Use the wire id if one matches up
      final toId = graphIds.replacementVertexId(component.toId);
      final fromId = graphIds.replacementVertexId(component.fromId);

      final edge = edgesById[graphIds.edgeId(component.id)];
      final ComponentModel componentWithEdge;
      if (edge == null) {
        componentWithEdge = component;
      } else {
        componentWithEdge = component.copyWithEdge(edge);
      }
      newComponents.add(componentWithEdge.copyWith(toId: toId, fromId: fromId));
    }
    return copyWith(endpoints: newEndpoints, components: newComponents);
  }
}
