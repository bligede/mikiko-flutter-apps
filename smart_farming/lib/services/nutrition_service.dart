import '../models/nutrition.dart';
import '../models/soil_measurement.dart';

class NutritionService {
  static NutritionAssessment assess(
      SoilMeasurement m, NutritionTargets targets) {
    if (!m.canRecommend) {
      throw ArgumentError(
          'Rekomendasi menunggu satuan sensor tervalidasi dan pengukuran 7-in-1 lengkap.');
    }
    if (!targets.isValid ||
        ![m.moisture, m.temperature, m.ph, m.ec].every((v) => v.isFinite) ||
        m.ph < 0 ||
        m.ph > 14 ||
        m.ec < 0 ||
        m.moisture < 0 ||
        m.moisture > 100 ||
        [m.nitrogen, m.phosphorus, m.potassium].any((v) => v < 0)) {
      throw ArgumentError('Pengukuran atau target pembanding tidak valid.');
    }
    final preview = m.quality != 'sensor_read';
    final highEc = m.ec > targets.ecMax;
    final actions = <String>[];
    if (preview) {
      actions.add(
          'Pratinjau: data ${m.quality == 'simulated' ? 'simulasi' : 'belum tervalidasi'}. '
          'Gunakan pembacaan sensor terverifikasi dan uji tanah untuk keputusan pemupukan.');
    }
    if (targets.isExample) {
      actions.add(
          'Target yang dipakai adalah contoh pembanding, bukan standar kebutuhan tanaman. '
          'Ganti dengan target dari validasi lahan atau pendamping pertanian.');
    }
    if (highEc) {
      actions.add(
          'EC melewati ambang pembanding. Tunda penambahan pupuk dan periksa '
          'kelembapan, kualitas air, serta metode pengukuran EC sebelum menambah garam pupuk.');
    }
    if (m.ph < targets.phMin || m.ph > targets.phMax) {
      actions.add(
          'pH berada di luar rentang pembanding. Periksa kembali pH dan '
          'ketersediaan hara; kebutuhan pengapuran/pengasaman perlu uji tanah, bukan pH saja.');
    }
    final nutrients = [
      NutrientAdvice('Nitrogen (N)', m.nitrogen.toDouble(), targets.n,
          'sumber N tunggal, misalnya urea'),
      NutrientAdvice('Fosfor (P)', m.phosphorus.toDouble(), targets.p,
          'sumber fosfat, misalnya SP-36'),
      NutrientAdvice('Kalium (K)', m.potassium.toDouble(), targets.k,
          'sumber kalium, misalnya KCl; cocokkan dengan kepekaan tanaman terhadap klorida'),
    ];
    for (final item in nutrients) {
      if (item.below && !highEc) {
        actions.add(
            '${item.name} di bawah target pembanding. Pertimbangkan ${item.source} '
            'setelah kebutuhan hara dikonfirmasi; sesuaikan dengan fase pertumbuhan.');
      } else if (item.above) {
        actions.add(
            '${item.name} di atas target pembanding. Hindari menambah unsur ini '
            'tanpa konfirmasi kebutuhan; perhatikan kandungan pupuk majemuk.');
      }
    }
    if (!nutrients.any((v) => v.below) && !highEc) {
      actions.add(
          'Tidak ada unsur di bawah target pembanding. Pantau pertumbuhan dan '
          'ulang pengukuran; tidak perlu mengejar nilai sensor yang semakin tinggi.');
    }
    actions.add(
        'Ambil beberapa titik yang mewakili plot. Pembacaan NPK probe tidak '
        'langsung dikonversi menjadi kg pupuk/ha tanpa kalibrasi dan rekomendasi kebutuhan hara.');
    return NutritionAssessment(
        nutrients: nutrients,
        actions: actions,
        holdFertilizer: highEc,
        isPreview: preview);
  }

  /// The caller supplies a validated nutrient requirement in kg/ha, NOT a
  /// soil-probe concentration in mg/kg. P and K inputs use label P2O5/K2O basis.
  static double fertilizerKg(
      {required double nutrientKgHa,
      required double areaM2,
      required double gradePercent}) {
    if (![nutrientKgHa, areaM2, gradePercent].every((v) => v.isFinite) ||
        nutrientKgHa < 0 ||
        areaM2 <= 0 ||
        gradePercent <= 0 ||
        gradePercent > 100) {
      throw ArgumentError(
          'Kebutuhan hara, luas, atau kadar pupuk tidak valid.');
    }
    return nutrientKgHa * areaM2 / 10000 / (gradePercent / 100);
  }
}
