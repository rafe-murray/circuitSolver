import 'package:flutter/material.dart';

import 'package:frontend/data/model/circuit_models.dart';
import 'package:frontend/data/model/selection.dart';
import 'package:frontend/ui/core/themes/circuit_theme.dart';
import 'package:frontend/ui/widgets/component_icon.dart';

part 'add_component_tool.dart';
part 'selection_tool.dart';

final class ToolMeta {
  final String id;
  final String name;
  final Widget icon;
  const ToolMeta._({required this.id, required this.name, required this.icon});
}

final class ToolGroup {
  final List<ToolMeta> tools;
  const ToolGroup(this.tools);
}

final toolGroups = <ToolGroup>[addComponentToolGroup, selectionToolGroup];

sealed class Tool {
  final ToolMeta meta;
  final CircuitModel circuit;

  const Tool._({required this.meta, required this.circuit});
  factory Tool.fromMeta({
    required ToolMeta meta,
    required CircuitModel circuit,
  }) {
    final constructor = _toolsById[meta.id];
    return constructor!(circuit: circuit);
  }
}

final Map<String, Tool Function({required CircuitModel circuit})> _toolsById =
    Map.fromEntries([
      ...componentToolIdToBranch.entries.map(
        (entry) => MapEntry(
          entry.key,
          ({required CircuitModel circuit}) => AddComponentTool._(
            branch: entry.value(),
            id: entry.key,
            circuit: circuit,
          ),
        ),
      ),
      ...selectionToolConstructors.entries,
    ]);
