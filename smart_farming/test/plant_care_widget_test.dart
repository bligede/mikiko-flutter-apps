import 'dart:typed_data';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:image/image.dart' as image;
import 'package:image_picker/image_picker.dart';
import 'package:provider/provider.dart';
import 'package:smart_farming/models/leaf_report.dart';
import 'package:smart_farming/models/soil_measurement.dart';
import 'package:smart_farming/screens/leaf_health_screen.dart';
import 'package:smart_farming/screens/nutrition_screen.dart';
import 'package:smart_farming/services/leaf_ai_service.dart';
import 'package:smart_farming/state/app_state.dart';
import 'plant_care_test.dart' show leafJson;

class StubLeafAi extends LeafAiService {
  bool fail = false;
  @override
  Future<PreparedLeafImage> prepareImage(Uint8List bytes) async => PreparedLeafImage(bytes, bytes);
  @override
  Future<LeafReport> analyze(
      {required PreparedLeafImage photo,
      required String farmId,
      required String crop,
      required String stage,
      String notes = '',
      SoilMeasurement? soil}) async {
    if (fail) throw const LeafAnalysisException('Internet uji tidak tersedia.');
    return LeafReport.fromJson(
        {...leafJson(), 'farm_id': farmId, 'crop': crop});
  }
}

void main() {
  for (final width in [320.0, 390.0]) {
    testWidgets('nutrition and leaf capture flow at ${width.toInt()}px',
        (tester) async {
      tester.view.devicePixelRatio = 1;
      tester.view.physicalSize = Size(width, 900);
      addTearDown(tester.view.resetPhysicalSize);
      addTearDown(tester.view.resetDevicePixelRatio);
      final state = AppState();
      addTearDown(state.dispose);
      Widget app(Widget child) => ChangeNotifierProvider.value(
          value: state, child: MaterialApp(home: child));
      await tester.pumpWidget(app(const NutritionScreen()));
      await tester.pumpAndSettle();
      expect(find.text('Rekomendasi Nutrisi'), findsOneWidget);
      expect(find.text('Pratinjau • data simulasi'), findsOneWidget);
      expect(tester.takeException(), isNull);
      final service = StubLeafAi();
      final bytes = Uint8List.fromList(
          image.encodeJpg(image.Image(width: 32, height: 32)));
      await tester.pumpWidget(app(LeafHealthScreen(
          service: service,
          pickImage: (_) async => XFile.fromData(bytes,
              mimeType: 'image/jpeg', name: 'leaf.jpg'))));
      await tester.pumpAndSettle();
      await tester.tap(find.text('Ambil foto daun'));
      await tester.pumpAndSettle();
      await tester.scrollUntilVisible(find.text('Kirim foto & analisis AI'), 250,
          scrollable: find.byType(Scrollable).first);
      await tester.pumpAndSettle();
      await tester.tap(find.text('Kirim foto & analisis AI'));
      await tester.pumpAndSettle();
      expect(state.leafReports.length, 1);
      await tester.scrollUntilVisible(find.text('Ada indikasi masalah').first, 250,
          scrollable: find.byType(Scrollable).first);
      await tester.pumpAndSettle();
      expect(find.text('Ada indikasi masalah'), findsWidgets);
      expect(tester.takeException(), isNull);
      await tester.pumpWidget(const SizedBox.shrink());
    });
  }
  testWidgets('cancel and failed analysis never create a fabricated report',
      (tester) async {
    final state = AppState();
    addTearDown(state.dispose);
    final service = StubLeafAi()..fail = true;
    var cancelled = true;
    final bytes =
        Uint8List.fromList(image.encodeJpg(image.Image(width: 32, height: 32)));
    await tester.pumpWidget(ChangeNotifierProvider.value(
        value: state,
        child: MaterialApp(
            home: LeafHealthScreen(
                service: service,
                pickImage: (_) async =>
                    cancelled ? null : XFile.fromData(bytes)))));
    await tester.tap(find.text('Ambil foto daun'));
    await tester.pumpAndSettle();
    expect(state.leafReports, isEmpty);
    cancelled = false;
    await tester.tap(find.text('Galeri'));
    await tester.pumpAndSettle();
    await tester.scrollUntilVisible(find.text('Kirim foto & analisis AI'), 250,
        scrollable: find.byType(Scrollable).first);
    await tester.pumpAndSettle();
    await tester.tap(find.text('Kirim foto & analisis AI'));
    await tester.pumpAndSettle();
    await tester.scrollUntilVisible(find.text('Internet uji tidak tersedia.'), 200,
        scrollable: find.byType(Scrollable).first);
    await tester.pumpAndSettle();
    expect(find.text('Internet uji tidak tersedia.'), findsOneWidget);
    expect(state.leafReports, isEmpty);
    expect(tester.takeException(), isNull);
    await tester.pumpWidget(const SizedBox.shrink());
  });
}
