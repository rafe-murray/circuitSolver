/// Ids for the items in a [CircuitModel].
///
/// Each id is unique among items of the same kind within a single circuit and
/// fits in an int32, matching the ids used by the solver's protobuf messages.
/// They are extension types, so they cost nothing at runtime but cannot be
/// mixed up with each other or with a plain [int].
library;

import 'package:frontend/data/model/circuit_models.dart';

/// Id of an [EndpointModel]
extension type const EndpointId(int value) {}

/// Id of a [ComponentModel]
extension type const ComponentId(int value) {}

/// Id of a [WireModel]
extension type const WireId(int value) {}
