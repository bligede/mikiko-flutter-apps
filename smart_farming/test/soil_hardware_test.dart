import 'package:flutter_test/flutter_test.dart';
import 'package:smart_farming/models/soil_measurement.dart';
import 'package:smart_farming/models/nutrition.dart';
import 'package:smart_farming/services/nutrition_service.dart';

Map<String, dynamic> payload() => {
      'protocol_version': 3,
      'measurement_id': 'physical-001',
      'farm_id': 'farm-b',
      'plot_id': 'demplot-02',
      'plot_name': 'Demplot 2',
      'mode': '7in1',
      'quality': 'profile_unverified',
      'profile_verified': false,
      'raw': <String, int?>{
        'n': 4,
        'p': 7,
        'k': 17,
        'moisture': 237,
        'temperature': 306,
        'ec': 106,
        'ph': 78
      },
    };
void main() {
  test('physical RAW data preserves identity and never exports guessed units',
      () {
    final received = DateTime.utc(2026, 11, 2, 5);
    final m = SoilMeasurement.fromHardware(payload(),
        receivedAt: received, deviceUid: 'device-a');
    expect(m.farmId, 'farm-b');
    expect(m.plot, 'demplot-02');
    expect(m.displayPlot, 'Demplot 2');
    expect(m.isRaw, isTrue);
    expect(m.canRecommend, isFalse);
    expect(m.rawValues['ph'], 78);
    expect(m.receivedAt, received);
    expect(m.toJson()['timestamp'], isNull);
    expect(m.toJson().containsKey('n_mg_kg'), isFalse);
    expect(m.toJson().containsKey('ph'), isFalse);
    expect(() => NutritionService.assess(m, const NutritionTargets()),
        throwsArgumentError);
    final restored = SoilMeasurement.fromJson(m.toJson());
    expect(restored.rawValues, m.rawValues);
    expect(restored.time, m.time);
    expect(restored.isRaw, isTrue);
  });
  test('NPK-only records preserve unmeasured environmental fields as null', () {
    final p = payload();
    p['mode'] = 'npk';
    (p['raw'] as Map<String,int?>).addAll(
        {'moisture': null, 'temperature': null, 'ec': null, 'ph': null});
    final m = SoilMeasurement.fromHardware(p,
        receivedAt: DateTime.now(), deviceUid: 'device-a');
    expect(m.rawValues['ph'], isNull);
    expect(m.mode, 'npk');
    expect(m.canRecommend, isFalse);
  });
  test('unsupported protocol and missing validated values are rejected', () {
    final p = payload();
    p['protocol_version'] = 999;
    expect(
        () => SoilMeasurement.fromHardware(p,
            receivedAt: DateTime.now(), deviceUid: 'device-a'),
        throwsFormatException);
    p['protocol_version'] = 3;
    p['quality'] = 'sensor_read';
    expect(
        () => SoilMeasurement.fromHardware(p,
            receivedAt: DateTime.now(), deviceUid: 'device-a'),
        throwsFormatException);
  });
}
