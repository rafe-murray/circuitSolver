import 'dart:ui';

import 'package:flutter_test/flutter_test.dart';
import 'package:frontend/data/model/circuit_models.dart';
import 'package:uuid/uuid.dart';

void main() {
  group('CircuitModel', () {
    final circuit = CircuitModel(
      id: Uuid().v7obj(),
      name: 'series',
      endpoints: {
        const EndpointId(0): const EndpointModel(
          pos: Offset(0, 0),
          id: EndpointId(0),
          voltage: Voltage(volts: 0),
        ),
        const EndpointId(3): const EndpointModel(
          pos: Offset(0, 1),
          id: EndpointId(3),
        ),
      },
      components: [
        ComponentModel(
          id: const ComponentId(1),
          fromId: const EndpointId(0),
          toId: const EndpointId(3),
          branch: Resistor(resistance: const Resistance(ohms: 2)),
        ),
      ],
      wires: [
        const WireModel(
          id: WireId(0),
          endpoint1Id: EndpointId(0),
          endpoint2Id: EndpointId(3),
        ),
      ],
    );

    test('round trips through JSON', () {
      final decoded = CircuitModelMapper.fromJson(circuit.toJson());

      expect(decoded.endpoints.keys, [
        const EndpointId(0),
        const EndpointId(3),
      ]);
      expect(decoded.endpoints[const EndpointId(3)]!.id, const EndpointId(3));
      expect(decoded.components.single.id, const ComponentId(1));
      expect(decoded.components.single.toId, const EndpointId(3));
      expect(decoded.wires.single.endpoint2Id, const EndpointId(3));
    });

    test('allocates ids one past the largest in use', () {
      expect(circuit.nextEndpointId(), const EndpointId(4));
      expect(circuit.nextComponentId(), const ComponentId(2));
      expect(circuit.nextWireId(), const WireId(1));
    });

    test('allocates id 0 when there are no items', () {
      final empty = CircuitModel(
        id: Uuid().v7obj(),
        name: null,
        endpoints: {},
        components: [],
        wires: [],
      );
      expect(empty.nextEndpointId(), const EndpointId(0));
      expect(empty.nextComponentId(), const ComponentId(0));
      expect(empty.nextWireId(), const WireId(0));
    });
  });
}
