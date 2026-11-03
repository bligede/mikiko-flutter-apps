import 'dart:convert';

import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:provider/provider.dart';
import 'package:smart_farming/models/soil_measurement.dart';
import 'package:smart_farming/screens/soil_tester_screen.dart';
import 'package:smart_farming/services/demo_storage.dart';
import 'package:smart_farming/services/soil_device_service.dart';
import 'package:smart_farming/state/app_state.dart';

class _HardwareFeed implements SoilDeviceService {
  _HardwareFeed(this.values);
  final List<SoilMeasurement> values;
  @override
  Stream<List<SoilMeasurement>> measurements() => Stream.value(values);
  @override
  dynamic noSuchMethod(Invocation invocation) => super.noSuchMethod(invocation);
}

class _MemoryStorage implements DemoStorage {
  String? value;
  @override
  String? read() => value;
  @override
  Future<void> write(String value) async {
    this.value = value;
  }
}

SoilMeasurement sample(String farm) => SoilMeasurement.fromHardware({
      'protocol_version': 3,
      'measurement_id': 'hardware-$farm',
      'farm_id': farm,
      'plot_id': 'demplot-02',
      'plot_name': 'Demplot 2',
      'mode': '7in1',
      'quality': 'profile_unverified',
      'profile_verified': false,
      'raw': {
        'n': 4,
        'p': 7,
        'k': 17,
        'moisture': 237,
        'temperature': 306,
        'ec': 106,
        'ph': 78
      },
    }, receivedAt: DateTime.utc(2027), deviceUid: 'device-a');

void main() {
  testWidgets('live hardware merges by farm and never enters simulation writes',
      (tester) async {
    final storage = _MemoryStorage();
    final state = AppState(
        storage: storage,
        soilDevices: _HardwareFeed([sample('farm-a'), sample('farm-b')]));
    addTearDown(state.dispose);
    await tester.pump();
    expect(state.measurements.where((m) => m.isHardware).single.id,
        'hardware-farm-a');
    state.notifyListeners();
    await state.flush();
    final snapshot = jsonDecode(storage.value!) as Map;
    expect((snapshot['soil'] as List).any((m) => m['source'] == 'soil_tester'),
        isFalse);
  });
  testWidgets(
      '320px result sheet shows RAW values and disables recommendations',
      (tester) async {
    await tester.binding.setSurfaceSize(const Size(320, 740));
    addTearDown(() => tester.binding.setSurfaceSize(null));
    final state = AppState(soilDevices: _HardwareFeed([sample('farm-a')]));
    await tester.pumpWidget(ChangeNotifierProvider.value(
        value: state, child: const MaterialApp(home: SoilTesterScreen())));
    await tester.pumpAndSettle();
    final row = find.text('Demplot 2 / Soil tester');
    await tester.scrollUntilVisible(row, 400,scrollable:find.byType(Scrollable).first);
    await tester.tap(row);
    await tester.pumpAndSettle();
    expect(find.text('78 RAW'), findsOneWidget);
    expect(find.text('Sensor fisik • RAW belum tervalidasi'), findsOneWidget);
    final button = tester.widget<FilledButton>(
        find.widgetWithText(FilledButton, 'Lihat rekomendasi nutrisi'));
    expect(button.onPressed, isNull);
    expect(tester.takeException(), isNull);
    await tester.pumpWidget(const SizedBox());
    state.dispose();
  });
}
