import 'dart:convert';

class LeafPossibility {
  const LeafPossibility({required this.name, required this.evidence});
  final String name, evidence;
  Map<String, dynamic> toJson() => {'name': name, 'evidence': evidence};
  factory LeafPossibility.fromJson(Map<String, dynamic> j) => LeafPossibility(
      name: _text(j['name'], 160), evidence: _text(j['evidence'], 600));
}

String _text(dynamic value, int max) {
  if (value is! String || value.trim().isEmpty || value.length > max) {
    throw const FormatException('Respons analisis tidak lengkap. Coba ulang.');
  }
  return value.trim();
}

List<String> _list(dynamic value) {
  if (value is! List || value.length > 8) {
    throw const FormatException('Daftar analisis tidak valid.');
  }
  return value.map((v) => _text(v, 800)).toList();
}

class LeafReport {
  const LeafReport(
      {required this.id,
      required this.farmId,
      required this.crop,
      required this.time,
      required this.status,
      required this.confidence,
      required this.summary,
      required this.observations,
      required this.possibilities,
      required this.actions,
      required this.followUp,
      required this.thumbnailBase64,
      required this.model,
      this.soilMeasurementId,
      this.notes = ''});
  final String id,
      farmId,
      crop,
      status,
      confidence,
      summary,
      thumbnailBase64,
      model,
      notes;
  final String? soilMeasurementId;
  final DateTime time;
  final List<String> observations, actions, followUp;
  final List<LeafPossibility> possibilities;
  bool get needsRetake => status == 'not_a_leaf' || status == 'poor_image';
  String get statusLabel => switch (status) {
        'healthy' => 'Tidak tampak gejala jelas',
        'suspected_issue' => 'Ada indikasi masalah',
        'poor_image' => 'Foto perlu diulang',
        'not_a_leaf' => 'Objek bukan daun',
        _ => 'Belum dapat disimpulkan',
      };
  Map<String, dynamic> toJson() => {
        'id': id,
        'farm_id': farmId,
        'crop': crop,
        'time': time.toIso8601String(),
        'status': status,
        'confidence': confidence,
        'summary': summary,
        'observations': observations,
        'possibilities': possibilities.map((p) => p.toJson()).toList(),
        'actions': actions,
        'follow_up': followUp,
        'thumbnail_base64': thumbnailBase64,
        'model': model,
        'soil_measurement_id': soilMeasurementId,
        'notes': notes,
      };
  factory LeafReport.fromJson(Map<String, dynamic> j) {
    final thumbnail = j['thumbnail_base64'] as String? ?? '';
    if (thumbnail.length > 150000) {
      throw const FormatException('Thumbnail terlalu besar.');
    }
    if (thumbnail.isNotEmpty) base64Decode(thumbnail);
    final status = j['status'];
    final confidence = j['confidence'];
    if (!['healthy', 'suspected_issue', 'uncertain', 'not_a_leaf', 'poor_image']
            .contains(status) ||
        !['low', 'medium', 'high'].contains(confidence)) {
      throw const FormatException('Status analisis tidak valid.');
    }
    final raw = j['possibilities'];
    if (raw is! List || raw.length > 3) {
      throw const FormatException('Dugaan analisis tidak valid.');
    }
    final possibilities = raw
        .map((v) =>
            LeafPossibility.fromJson(Map<String, dynamic>.from(v as Map)))
        .toList();
    if ((status == 'not_a_leaf' ||
            status == 'poor_image' ||
            status == 'healthy') &&
        possibilities.isNotEmpty) {
      throw const FormatException(
          'Foto tidak layak tidak boleh menghasilkan dugaan penyakit.');
    }
    return LeafReport(
        id: _text(j['id'], 150),
        farmId: _text(j['farm_id'], 150),
        crop: _text(j['crop'], 100),
        time: DateTime.parse(j['time'] as String),
        status: status as String,
        confidence: confidence as String,
        summary: _text(j['summary'], 1800),
        observations: _list(j['observations']),
        possibilities: possibilities,
        actions: _list(j['actions']),
        followUp: _list(j['follow_up']),
        thumbnailBase64: thumbnail,
        model: _text(j['model'], 100),
        soilMeasurementId: j['soil_measurement_id'] as String?,
        notes: j['notes'] as String? ?? '');
  }
}
