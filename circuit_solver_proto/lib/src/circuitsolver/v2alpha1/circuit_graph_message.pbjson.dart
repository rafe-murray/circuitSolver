// This is a generated file - do not edit.
//
// Generated from circuitsolver/v2alpha1/circuit_graph_message.proto.

// @dart = 3.3

// ignore_for_file: annotate_overrides, camel_case_types, comment_references
// ignore_for_file: constant_identifier_names
// ignore_for_file: curly_braces_in_flow_control_structures
// ignore_for_file: deprecated_member_use_from_same_package, library_prefixes
// ignore_for_file: non_constant_identifier_names, prefer_relative_imports
// ignore_for_file: unused_import

import 'dart:convert' as $convert;
import 'dart:core' as $core;
import 'dart:typed_data' as $typed_data;

@$core.Deprecated('Use circuitGraphMessageDescriptor instead')
const CircuitGraphMessage$json = {
  '1': 'CircuitGraphMessage',
  '2': [
    {
      '1': 'vertices',
      '3': 1,
      '4': 3,
      '5': 11,
      '6': '.circuitsolver.v2alpha1.CircuitGraphMessage.Vertex',
      '10': 'vertices'
    },
  ],
  '3': [CircuitGraphMessage_Edge$json, CircuitGraphMessage_Vertex$json],
};

@$core.Deprecated('Use circuitGraphMessageDescriptor instead')
const CircuitGraphMessage_Edge$json = {
  '1': 'Edge',
  '2': [
    {'1': 'id', '3': 1, '4': 1, '5': 5, '10': 'id'},
    {'1': 'to_id', '3': 2, '4': 1, '5': 5, '10': 'toId'},
    {'1': 'current', '3': 3, '4': 1, '5': 1, '10': 'current'},
    {
      '1': 'current_source',
      '3': 4,
      '4': 1,
      '5': 11,
      '6': '.circuitsolver.v2alpha1.CircuitGraphMessage.Edge.CurrentSource',
      '9': 0,
      '10': 'currentSource'
    },
    {
      '1': 'ideal_diode',
      '3': 5,
      '4': 1,
      '5': 11,
      '6': '.circuitsolver.v2alpha1.CircuitGraphMessage.Edge.IdealDiode',
      '9': 0,
      '10': 'idealDiode'
    },
    {
      '1': 'real_diode',
      '3': 6,
      '4': 1,
      '5': 11,
      '6': '.circuitsolver.v2alpha1.CircuitGraphMessage.Edge.RealDiode',
      '9': 0,
      '10': 'realDiode'
    },
    {
      '1': 'resistor',
      '3': 7,
      '4': 1,
      '5': 11,
      '6': '.circuitsolver.v2alpha1.CircuitGraphMessage.Edge.Resistor',
      '9': 0,
      '10': 'resistor'
    },
    {
      '1': 'voltage_source',
      '3': 8,
      '4': 1,
      '5': 11,
      '6': '.circuitsolver.v2alpha1.CircuitGraphMessage.Edge.VoltageSource',
      '9': 0,
      '10': 'voltageSource'
    },
    {
      '1': 'zener_diode',
      '3': 9,
      '4': 1,
      '5': 11,
      '6': '.circuitsolver.v2alpha1.CircuitGraphMessage.Edge.ZenerDiode',
      '9': 0,
      '10': 'zenerDiode'
    },
  ],
  '3': [
    CircuitGraphMessage_Edge_CurrentSource$json,
    CircuitGraphMessage_Edge_IdealDiode$json,
    CircuitGraphMessage_Edge_RealDiode$json,
    CircuitGraphMessage_Edge_Resistor$json,
    CircuitGraphMessage_Edge_VoltageSource$json,
    CircuitGraphMessage_Edge_ZenerDiode$json
  ],
  '8': [
    {'1': 'specific_branch'},
  ],
};

@$core.Deprecated('Use circuitGraphMessageDescriptor instead')
const CircuitGraphMessage_Edge_CurrentSource$json = {
  '1': 'CurrentSource',
  '2': [
    {'1': 'voltage', '3': 1, '4': 1, '5': 1, '10': 'voltage'},
  ],
};

@$core.Deprecated('Use circuitGraphMessageDescriptor instead')
const CircuitGraphMessage_Edge_IdealDiode$json = {
  '1': 'IdealDiode',
  '2': [
    {'1': 'voltage', '3': 1, '4': 1, '5': 1, '10': 'voltage'},
  ],
};

@$core.Deprecated('Use circuitGraphMessageDescriptor instead')
const CircuitGraphMessage_Edge_RealDiode$json = {
  '1': 'RealDiode',
  '2': [
    {'1': 'i0', '3': 1, '4': 1, '5': 1, '10': 'i0'},
    {'1': 'vt', '3': 2, '4': 1, '5': 1, '10': 'vt'},
    {'1': 'n', '3': 3, '4': 1, '5': 1, '10': 'n'},
  ],
};

@$core.Deprecated('Use circuitGraphMessageDescriptor instead')
const CircuitGraphMessage_Edge_Resistor$json = {
  '1': 'Resistor',
  '2': [
    {'1': 'resistance', '3': 1, '4': 1, '5': 1, '10': 'resistance'},
  ],
};

@$core.Deprecated('Use circuitGraphMessageDescriptor instead')
const CircuitGraphMessage_Edge_VoltageSource$json = {
  '1': 'VoltageSource',
  '2': [
    {'1': 'voltage', '3': 1, '4': 1, '5': 1, '10': 'voltage'},
  ],
};

@$core.Deprecated('Use circuitGraphMessageDescriptor instead')
const CircuitGraphMessage_Edge_ZenerDiode$json = {
  '1': 'ZenerDiode',
  '2': [
    {'1': 'vzt', '3': 1, '4': 1, '5': 1, '10': 'vzt'},
    {'1': 'rzt', '3': 2, '4': 1, '5': 1, '10': 'rzt'},
    {'1': 'izt', '3': 3, '4': 1, '5': 1, '10': 'izt'},
  ],
};

@$core.Deprecated('Use circuitGraphMessageDescriptor instead')
const CircuitGraphMessage_Vertex$json = {
  '1': 'Vertex',
  '2': [
    {'1': 'id', '3': 1, '4': 1, '5': 5, '10': 'id'},
    {'1': 'voltage', '3': 2, '4': 1, '5': 1, '10': 'voltage'},
    {
      '1': 'outgoing',
      '3': 3,
      '4': 3,
      '5': 11,
      '6': '.circuitsolver.v2alpha1.CircuitGraphMessage.Edge',
      '10': 'outgoing'
    },
  ],
};

/// Descriptor for `CircuitGraphMessage`. Decode as a `google.protobuf.DescriptorProto`.
final $typed_data.Uint8List circuitGraphMessageDescriptor = $convert.base64Decode(
    'ChNDaXJjdWl0R3JhcGhNZXNzYWdlEk4KCHZlcnRpY2VzGAEgAygLMjIuY2lyY3VpdHNvbHZlci'
    '52MmFscGhhMS5DaXJjdWl0R3JhcGhNZXNzYWdlLlZlcnRleFIIdmVydGljZXMayQcKBEVkZ2US'
    'DgoCaWQYASABKAVSAmlkEhMKBXRvX2lkGAIgASgFUgR0b0lkEhgKB2N1cnJlbnQYAyABKAFSB2'
    'N1cnJlbnQSZwoOY3VycmVudF9zb3VyY2UYBCABKAsyPi5jaXJjdWl0c29sdmVyLnYyYWxwaGEx'
    'LkNpcmN1aXRHcmFwaE1lc3NhZ2UuRWRnZS5DdXJyZW50U291cmNlSABSDWN1cnJlbnRTb3VyY2'
    'USXgoLaWRlYWxfZGlvZGUYBSABKAsyOy5jaXJjdWl0c29sdmVyLnYyYWxwaGExLkNpcmN1aXRH'
    'cmFwaE1lc3NhZ2UuRWRnZS5JZGVhbERpb2RlSABSCmlkZWFsRGlvZGUSWwoKcmVhbF9kaW9kZR'
    'gGIAEoCzI6LmNpcmN1aXRzb2x2ZXIudjJhbHBoYTEuQ2lyY3VpdEdyYXBoTWVzc2FnZS5FZGdl'
    'LlJlYWxEaW9kZUgAUglyZWFsRGlvZGUSVwoIcmVzaXN0b3IYByABKAsyOS5jaXJjdWl0c29sdm'
    'VyLnYyYWxwaGExLkNpcmN1aXRHcmFwaE1lc3NhZ2UuRWRnZS5SZXNpc3RvckgAUghyZXNpc3Rv'
    'chJnCg52b2x0YWdlX3NvdXJjZRgIIAEoCzI+LmNpcmN1aXRzb2x2ZXIudjJhbHBoYTEuQ2lyY3'
    'VpdEdyYXBoTWVzc2FnZS5FZGdlLlZvbHRhZ2VTb3VyY2VIAFINdm9sdGFnZVNvdXJjZRJeCgt6'
    'ZW5lcl9kaW9kZRgJIAEoCzI7LmNpcmN1aXRzb2x2ZXIudjJhbHBoYTEuQ2lyY3VpdEdyYXBoTW'
    'Vzc2FnZS5FZGdlLlplbmVyRGlvZGVIAFIKemVuZXJEaW9kZRopCg1DdXJyZW50U291cmNlEhgK'
    'B3ZvbHRhZ2UYASABKAFSB3ZvbHRhZ2UaJgoKSWRlYWxEaW9kZRIYCgd2b2x0YWdlGAEgASgBUg'
    'd2b2x0YWdlGjkKCVJlYWxEaW9kZRIOCgJpMBgBIAEoAVICaTASDgoCdnQYAiABKAFSAnZ0EgwK'
    'AW4YAyABKAFSAW4aKgoIUmVzaXN0b3ISHgoKcmVzaXN0YW5jZRgBIAEoAVIKcmVzaXN0YW5jZR'
    'opCg1Wb2x0YWdlU291cmNlEhgKB3ZvbHRhZ2UYASABKAFSB3ZvbHRhZ2UaQgoKWmVuZXJEaW9k'
    'ZRIQCgN2enQYASABKAFSA3Z6dBIQCgNyenQYAiABKAFSA3J6dBIQCgNpenQYAyABKAFSA2l6dE'
    'IRCg9zcGVjaWZpY19icmFuY2gagAEKBlZlcnRleBIOCgJpZBgBIAEoBVICaWQSGAoHdm9sdGFn'
    'ZRgCIAEoAVIHdm9sdGFnZRJMCghvdXRnb2luZxgDIAMoCzIwLmNpcmN1aXRzb2x2ZXIudjJhbH'
    'BoYTEuQ2lyY3VpdEdyYXBoTWVzc2FnZS5FZGdlUghvdXRnb2luZw==');
