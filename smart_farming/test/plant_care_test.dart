import 'dart:convert';
import 'dart:typed_data';
import 'package:image/image.dart' as image;
import 'package:flutter_test/flutter_test.dart';
import 'package:smart_farming/models/leaf_report.dart';
import 'package:smart_farming/models/nutrition.dart';
import 'package:smart_farming/models/soil_measurement.dart';
import 'package:smart_farming/services/cloud_record_codec.dart';
import 'package:smart_farming/services/nutrition_service.dart';
import 'package:smart_farming/services/leaf_ai_service.dart';
import 'package:smart_farming/state/app_state.dart';
import 'demo_v4_test.dart' show MemoryStorage;

SoilMeasurement soil({double ec = 700, String quality = 'simulated'}) =>
    SoilMeasurement(
        id: 'soil-one',
        farmId: 'farm-a',
        plot: 'Zona A',
        point: 'Titik 1',
        time: DateTime(2026, 10, 30),
        moisture: 45,
        temperature: 25,
        ph: 6.5,
        ec: ec,
        nitrogen: 20,
        phosphorus: 50,
        potassium: 60,
        quality: quality);

Map<String, dynamic> leafJson() => {
      'id': 'leaf-one',
      'farm_id': 'farm-a',
      'crop': 'Cabai',
      'time': '2026-10-30T12:00:00',
      'status': 'suspected_issue',
      'confidence': 'low',
      'summary': 'Ada bercak pada daun.',
      'observations': ['Bercak pada permukaan daun'],
      'possibilities': [
        {
          'name': 'Gangguan yang perlu diperiksa',
          'evidence': 'Bercak terlihat pada foto'
        }
      ],
      'actions': ['Periksa bagian bawah daun'],
      'follow_up': ['Amati sebaran gejala'],
      'thumbnail_base64': '',
      'model': 'test-fixture',
    };

void main() {
  test('retention keeps the latest 50 reports after cloud reload ordering',
      () async {
    final storage = MemoryStorage();
    final seed = AppState(storage: storage);
    seed.setNutritionTargets(const NutritionTargets());
    await seed.flush();
    seed.dispose();
    final snapshot = jsonDecode(storage.value!) as Map<String, dynamic>;
    snapshot['leafReports'] = [
      for (var i = 0; i < 50; i++)
        {
          ...leafJson(),
          'id': 'leaf-$i',
          'time': DateTime(2026, 10, 30)
              .add(Duration(minutes: i))
              .toIso8601String(),
        }
    ];
    storage.value = jsonEncode(snapshot);
    final state = AppState(storage: storage);
    state.addLeafReport(LeafReport.fromJson({
      ...leafJson(),
      'id': 'leaf-new',
      'time': DateTime(2026, 10, 30)
          .add(const Duration(minutes: 50))
          .toIso8601String()
    }));
    expect(state.leafReports.length, 50);
    expect(state.leafReports.any((r) => r.id == 'leaf-0'), isFalse);
    expect(state.leafReports.any((r) => r.id == 'leaf-49'), isTrue);
    await state.flush();
    state.dispose();
  });
  test('real image preparation bounds AI image and private thumbnail sizes',
      () async {
    final source = Uint8List.fromList(
        image.encodeJpg(image.Image(width: 1800, height: 900)));
    final prepared = await LeafAiService.prepare(source);
    final actual = image.decodeJpg(prepared.bytes)!;
    final thumb = image.decodeJpg(prepared.thumbnail)!;
    expect(actual.width, 1600);
    expect(thumb.width, 400);
    expect(base64Encode(prepared.thumbnail).length, lessThan(150000));
    await expectLater(LeafAiService.prepare(Uint8List(0)),
        throwsA(isA<LeafAnalysisException>()));
  });
  test('nutrition separates simulated preview, low N/K and above-target P', () {
    final report = NutritionService.assess(soil(), const NutritionTargets());
    expect(report.isPreview, isTrue);
    expect(report.nutrients.map((v) => v.below), [true, false, true]);
    expect(report.actions.any((v) => v.contains('urea')), isTrue);
    expect(report.actions.any((v) => v.contains('Hindari menambah')), isTrue);
    expect(report.actions.any((v) => v.contains('kg pupuk/ha')), isTrue);
  });
  test('EC above comparator holds fertilizer rather than suggesting more N/K',
      () {
    final report =
        NutritionService.assess(soil(ec: 4000), const NutritionTargets());
    expect(report.holdFertilizer, isTrue);
    expect(report.actions.any((v) => v.startsWith('Nitrogen (N) di bawah')),
        isFalse);
    expect(report.actions.any((v) => v.contains('Tunda penambahan')), isTrue);
  });
  test('fertilizer mass uses nutrient requirement kg/ha and actual area', () {
    expect(
        NutritionService.fertilizerKg(
            nutrientKgHa: 100, areaM2: 100, gradePercent: 46),
        closeTo(2.173913, .00001));
    expect(
        NutritionService.fertilizerKg(
            nutrientKgHa: 0, areaM2: 100, gradePercent: 36),
        0);
    for (final invalid in [0.0, -1.0, double.nan, double.infinity]) {
      expect(
          () => NutritionService.fertilizerKg(
              nutrientKgHa: 10, areaM2: invalid, gradePercent: 46),
          throwsArgumentError);
    }
    expect(
        () => NutritionService.fertilizerKg(
            nutrientKgHa: 10, areaM2: 100, gradePercent: 101),
        throwsArgumentError);
  });
  test(
      'invalid targets and nonfinite soil readings cannot produce recommendations',
      () {
    expect(
        () => NutritionService.assess(
            soil(), const NutritionTargets(phMin: 8, phMax: 7)),
        throwsArgumentError);
    expect(
        () => NutritionService.assess(
            soil(ec: double.nan), const NutritionTargets()),
        throwsArgumentError);
  });
  test(
      'measurement provenance survives serialization and old data remains simulated',
      () {
    expect(
        SoilMeasurement.fromJson(soil(quality: 'sensor_read').toJson()).quality,
        'sensor_read');
    final old = soil().toJson()..remove('quality');
    expect(SoilMeasurement.fromJson(old).quality, 'simulated');
  });
  test('leaf schema rejects a disease for non-leaf/poor/healthy photos', () {
    for (final status in ['not_a_leaf', 'poor_image', 'healthy']) {
      expect(() => LeafReport.fromJson({...leafJson(), 'status': status}),
          throwsFormatException);
      expect(
          LeafReport.fromJson(
              {...leafJson(), 'status': status, 'possibilities': []}).status,
          status);
    }
    expect(() => LeafReport.fromJson({...leafJson(), 'confidence': '100%'}),
        throwsFormatException);
    expect(
        () => LeafReport.fromJson(
            {...leafJson(), 'thumbnail_base64': 'invalid!'}),
        throwsFormatException);
  });
  test(
      'leaf history and nutrition targets persist privately and migrate old snapshots',
      () async {
    final storage = MemoryStorage();
    final state = AppState(storage: storage);
    state.setNutritionTargets(const NutritionTargets(n: 50, isExample: false));
    state.addLeafReport(LeafReport.fromJson(leafJson()));
    await state.flush();
    final records = CloudRecordCodec.records(storage.value!);
    expect(records.containsKey('leafReports/leaf-one'), isTrue);
    final restoredStorage = MemoryStorage()
      ..value = CloudRecordCodec.snapshot(records);
    final restored = AppState(storage: restoredStorage);
    expect(restored.leafReports.single.summary, 'Ada bercak pada daun.');
    expect(restored.nutritionTargets.n, 50);
    restored.selectFarm('farm-b');
    expect(restored.leafReports, isEmpty);
    final old = jsonDecode(storage.value!) as Map<String, dynamic>;
    old.remove('leafReports');
    old.remove('nutritionTargets');
    final migrated =
        AppState(storage: MemoryStorage()..value = jsonEncode(old));
    expect(migrated.storageError, isFalse);
    expect(migrated.leafReports, isEmpty);
    state.dispose();
    restored.dispose();
    migrated.dispose();
  });
}
