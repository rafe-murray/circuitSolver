import 'package:flutter_test/flutter_test.dart';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:frontend/config/repository_providers.dart';
import 'package:frontend/data/model/circuit_models.dart';
import 'package:frontend/data/services/local/local_storage_service.dart';
import 'package:frontend/data/services/local/model/circuit_local_storage_model.dart';
import 'package:frontend/data/model/selection.dart';
import 'package:frontend/ui/view_models/editor_view_model.dart';
import 'package:uuid/uuid.dart';

void main() {
  late ProviderContainer container;
  final circuitId = const Uuid().v7obj();

  setUp(() {
    container = ProviderContainer();
    addTearDown(container.dispose);
  });

  group('CurrentSelection', () {
    test('starts empty', () {
      expect(
        container.read(currentSelectionProvider(circuitId: circuitId)),
        Selection.empty,
      );
    });

    test('set replaces the selection', () {
      const componentId = ComponentId(0);
      container
          .read(currentSelectionProvider(circuitId: circuitId).notifier)
          .set(Selection(componentIds: {componentId}));

      expect(
        container
            .read(currentSelectionProvider(circuitId: circuitId))
            .componentIds,
        {componentId},
      );
    });

    test('clear empties the selection', () {
      final notifier = container.read(
        currentSelectionProvider(circuitId: circuitId).notifier,
      );
      notifier.set(Selection(endpointIds: {const EndpointId(0)}));
      notifier.clear();

      expect(
        container.read(currentSelectionProvider(circuitId: circuitId)).isEmpty,
        isTrue,
      );
    });

    test('selections are kept separate per circuit', () {
      final otherId = const Uuid().v7obj();
      container
          .read(currentSelectionProvider(circuitId: circuitId).notifier)
          .set(Selection(componentIds: {const ComponentId(0)}));

      expect(
        container.read(currentSelectionProvider(circuitId: otherId)).isEmpty,
        isTrue,
      );
    });
  });

  group('EditorViewModel', () {
    late CircuitSolverDatabase db;
    late LocalStorageService storage;

    setUp(() async {
      db = CircuitSolverDatabase.memory();
      addTearDown(db.close);
      storage = LocalStorageService(db: db);
      await storage.putCircuit(
        CircuitLocalStorageModel(
          id: circuitId,
          name: 'Test circuit',
          created: DateTime(2026),
          modified: DateTime(2026),
          circuit: CircuitModel(
            id: circuitId,
            name: 'Test circuit',
            components: [],
            wires: [],
            endpoints: {},
          ),
        ),
      );
    });

    ProviderContainer makeContainer() {
      final container = ProviderContainer(
        overrides: [databaseProvider.overrideWithValue(db)],
      );
      addTearDown(container.dispose);
      return container;
    }

    Future<CircuitModel> storedCircuit() async =>
        (await storage.getCircuit(circuitId)).valueOrThrow().circuit;

    test('addWire keeps the endpoints it creates', () async {
      final container = makeContainer();
      final provider = editorViewModelProvider(circuitId: circuitId);
      await container.read(provider.future);

      await container.read(provider.notifier).addWire();

      final circuit = await storedCircuit();
      final wire = circuit.wires.single;
      expect(
        circuit.endpoints.keys,
        unorderedEquals([wire.endpoint1Id, wire.endpoint2Id]),
      );
    });

    test('addComponent keeps the endpoints it creates', () async {
      final container = makeContainer();
      final provider = editorViewModelProvider(circuitId: circuitId);
      await container.read(provider.future);

      await container.read(provider.notifier).addComponent(const Resistor());

      final circuit = await storedCircuit();
      final component = circuit.components.single;
      expect(
        circuit.endpoints.keys,
        unorderedEquals([component.fromId, component.toId]),
      );
    });

    test('moveEndpoint has saved the new position when it returns', () async {
      final container = makeContainer();
      final provider = editorViewModelProvider(circuitId: circuitId);
      await container.read(provider.future);
      await container.read(provider.notifier).addWire();
      final endpointId = (await storedCircuit()).wires.single.endpoint1Id;

      await container
          .read(provider.notifier)
          .moveEndpoint(endpointId, const Offset(10, 20));

      expect(
        (await storedCircuit()).endpoints[endpointId]!.pos,
        const Offset(10, 20),
      );
    });

    test('undo and redo have saved the circuit when they return', () async {
      final container = makeContainer();
      final provider = editorViewModelProvider(circuitId: circuitId);
      await container.read(provider.future);
      final viewModel = container.read(provider.notifier);
      await viewModel.addWire();
      final endpointId = (await storedCircuit()).wires.single.endpoint1Id;
      final originalPos = (await storedCircuit()).endpoints[endpointId]!.pos;
      await viewModel.moveEndpoint(endpointId, const Offset(10, 20));

      await viewModel.undo();
      expect((await storedCircuit()).endpoints[endpointId]!.pos, originalPos);

      await viewModel.redo();
      expect(
        (await storedCircuit()).endpoints[endpointId]!.pos,
        const Offset(10, 20),
      );
    });
  });
}
