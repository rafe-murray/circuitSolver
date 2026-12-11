import 'dart:ffi';
import 'dart:typed_data';

import 'package:circuit_solver_proto/circuit_solver_proto.dart';
import 'package:ffi/ffi.dart';

import 'circuit_solver_bindings_generated.dart';

/// Exception thrown when the native circuitSolverLib returns an error.
///
/// The [code] is the [circuitsolver_error_t] returned by the native API. Use
/// [message] for a human-readable description suitable for logging or display.
final class CircuitSolverException implements Exception {
  /// Creates a [CircuitSolverException] with the given native error [code] and
  /// [message].
  const CircuitSolverException(this.code, this.message);

  /// The native error code returned by the library.
  ///
  /// One of:
  /// - [circuitsolver_error_t.CIRCUITSOLVER_ERROR_INVALID_INPUT] - the input
  ///   was malformed
  /// - [circuitsolver_error_t.CIRCUITSOLVER_ERROR_NO_SOLUTION] - the solver
  ///   could not find a solution
  /// - [circuitsolver_error_t.CIRCUITSOLVER_ERROR_FAILED_SERIALIZATION] - the
  ///   result could not be serialized
  /// - [circuitsolver_error_t.CIRCUITSOLVER_ERROR_TOO_MANY_DISCONTINUITIES] -
  ///   the circuit has too many nonlinear components to solve
  /// - [circuitsolver_error_t.CIRCUITSOLVER_ERROR_UNDERDETERMINED_SYSTEM] -
  ///   the circuit does not have a unique solution, e.g. it has floating nodes
  final circuitsolver_error_t code;

  /// Human-readable description of the error from the native library.
  final String message;

  @override
  String toString() => 'CircuitSolverException(${code.name}): $message';
}

/// Synchronously solves [inputBytes] (binary protobuf encoding of a
/// [CircuitGraphMessage]) using the native circuitSolverLib.
///
/// Returns the solved circuit as a binary protobuf [Uint8List].
///
/// Throws [CircuitSolverException] if the native library returns an error.
///
/// This call blocks the current thread for the duration of the solve, which
/// may be significant for large or complex circuits. It must only be called
/// from a dedicated non-UI isolate — use [solveCircuit] from [ffi_bridge.dart]
/// for the isolate-backed public API.
Uint8List solveCircuitSync(Uint8List inputBytes) {
  final inputLength = inputBytes.length;
  final inputPtr = malloc<Uint8>(inputLength);

  try {
    // Copy Dart bytes into native memory.
    inputPtr.asTypedList(inputLength).setAll(0, inputBytes);

    return using((arena) {
      final outputBufferPtr = arena<Pointer<Void>>();
      final outputLengthPtr = arena<Int>();

      final errorCode = solveGraphFromBuffer(
        inputPtr.cast<Void>(),
        inputLength,
        outputBufferPtr,
        outputLengthPtr,
      );

      if (errorCode != circuitsolver_error_t.CIRCUITSOLVER_ERROR_NO_ERROR) {
        final messagePtr = getErrorMessage(errorCode);
        final message = messagePtr.cast<Utf8>().toDartString();
        throw CircuitSolverException(errorCode, message);
      }

      final outputPtr = outputBufferPtr.value;
      final outputLength = outputLengthPtr.value;

      try {
        // Copy native output bytes into a Dart-owned Uint8List before freeing.
        final result = Uint8List.fromList(
          outputPtr.cast<Uint8>().asTypedList(outputLength),
        );
        return result;
      } finally {
        destroyGraphBuffer(outputPtr);
      }
    });
  } finally {
    malloc.free(inputPtr);
  }
}
