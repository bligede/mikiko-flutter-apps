/// Periodic portable measurements; never used as an automatic irrigation input.
class SoilMeasurement {
  const SoilMeasurement({
    required this.id,
    required this.farmId,
    required this.plot,
    required this.point,
    required this.time,
    required this.moisture,
    required this.temperature,
    required this.ph,
    required this.ec,
    required this.nitrogen,
    required this.phosphorus,
    required this.potassium,
    this.notes = '',
    this.quality = 'simulated',
    this.source = 'simulation',
    this.deviceId = 'soil-tester-01',
    this.plotName,
    this.mode = '7in1',
    this.rawValues = const {},
    this.receivedAt,
  });

  final String id;
  final String farmId;
  final String plot;
  final String point;
  final DateTime time;
  final double moisture;
  final double temperature;
  final double ph;
  final double ec;
  final int nitrogen;
  final int phosphorus;
  final int potassium;
  final String notes;
  final String quality;
  final String source;
  final String deviceId;
  final String? plotName;
  final String mode;
  final Map<String, int?> rawValues;
  final DateTime? receivedAt;
  bool get isHardware => source == 'soil_tester';
  bool get isRaw => isHardware && quality != 'sensor_read';
  bool get canRecommend => !isRaw && mode == '7in1';
  String get displayPlot => plotName ?? plot;

  factory SoilMeasurement.fromHardware(Map<String, dynamic> payload,
      {required DateTime receivedAt, required String deviceUid}) {
    if (payload['protocol_version'] != 3 ||
        !['profile_unverified', 'sensor_read'].contains(payload['quality']) ||
        payload['raw'] is! Map ||
        (payload['quality'] == 'sensor_read' && payload['scaled'] is! Map)) {
      throw const FormatException('Format hasil soil tester tidak didukung');
    }
    final raw = Map<String, dynamic>.from(payload['raw'] as Map);
    final scaled = Map<String, dynamic>.from(payload['scaled'] as Map? ?? {});
    const keys = ['n', 'p', 'k', 'moisture', 'temperature', 'ec', 'ph'];
    final full = payload['mode'] == '7in1';
    final verified = payload['quality'] == 'sensor_read';
    if ((!full && payload['mode'] != 'npk') ||
        payload['profile_verified'] != verified ||
        !keys.every((key) =>
            raw.containsKey(key) &&
            ((!full && keys.indexOf(key) >= 3)
                ? raw[key] == null
                : raw[key] is int && raw[key] >= 0 && raw[key] <= 65535)) ||
        (verified &&
            !keys.every((key) => (!full && keys.indexOf(key) >= 3)
                ? scaled[key] == null
                : scaled[key] is num && (scaled[key] as num).isFinite))) {
      throw const FormatException(
          'Nilai atau kelengkapan pembacaan sensor tidak valid');
    }
    double value(String key) => (scaled[key] as num?)?.toDouble() ?? 0;
    return SoilMeasurement(
      id: payload['measurement_id'] as String,
      farmId: payload['farm_id'] as String,
      plot: payload['plot_id'] as String,
      plotName: payload['plot_name'] as String,
      point: 'Soil tester',
      time: receivedAt,
      receivedAt: receivedAt,
      moisture: value('moisture'),
      temperature: value('temperature'),
      ph: value('ph'),
      ec: value('ec'),
      nitrogen: value('n').round(),
      phosphorus: value('p').round(),
      potassium: value('k').round(),
      quality: payload['quality'] as String,
      source: 'soil_tester',
      deviceId: deviceUid,
      mode: payload['mode'] as String,
      rawValues:
          raw.map((key, value) => MapEntry(key, (value as num?)?.toInt())),
      notes: 'Waktu yang ditampilkan adalah waktu diterima Firebase. '
          '${payload['quality'] == 'profile_unverified' ? 'Satuan sensor belum divalidasi; angka ditampilkan sebagai RAW.' : ''}',
    );
  }

  Map<String, dynamic> toJson() => {
        'measurement_id': id,
        'farm_id': farmId,
        'plot_id': plot,
        'point_id': point,
        'timestamp': isHardware ? null : time.toIso8601String(),
        if (!isRaw) ...{
          'soil_moisture': moisture,
          'soil_temperature': temperature,
          'ph': ph,
          'ec_us_cm': ec,
          'n_mg_kg': nitrogen,
          'p_mg_kg': phosphorus,
          'k_mg_kg': potassium,
        },
        'notes': notes,
        'device_id': deviceId,
        'source': source,
        'plot_name': plotName,
        'mode': mode,
        'raw': rawValues,
        'received_at': receivedAt?.toIso8601String(),
        'quality': quality,
        'protocol_version': isHardware ? 3 : 1,
      };

  factory SoilMeasurement.fromJson(Map<String, dynamic> j) => SoilMeasurement(
        id: j['measurement_id'] as String,
        farmId: j['farm_id'] as String,
        plot: j['plot_id'] as String,
        point: j['point_id'] as String,
        time: DateTime.parse((j['timestamp'] ?? j['received_at']) as String),
        moisture: (j['soil_moisture'] as num?)?.toDouble() ?? 0,
        temperature: (j['soil_temperature'] as num?)?.toDouble() ?? 0,
        ph: (j['ph'] as num?)?.toDouble() ?? 0,
        ec: (j['ec_us_cm'] as num?)?.toDouble() ?? 0,
        nitrogen: (j['n_mg_kg'] as num?)?.round() ?? 0,
        phosphorus: (j['p_mg_kg'] as num?)?.round() ?? 0,
        potassium: (j['k_mg_kg'] as num?)?.round() ?? 0,
        notes: j['notes'] as String? ?? '',
        quality: j['quality'] as String? ?? 'simulated',
        source: j['source'] as String? ?? 'simulation',
        deviceId: j['device_id'] as String? ?? 'soil-tester-01',
        plotName: j['plot_name'] as String?,
        mode: j['mode'] as String? ?? '7in1',
        rawValues: Map<String, dynamic>.from(j['raw'] as Map? ?? {})
            .map((k, v) => MapEntry(k, (v as num?)?.toInt())),
        receivedAt: DateTime.tryParse(j['received_at'] as String? ?? ''),
      );
}

enum DemoScenario { normal, dry, rain, offline }

extension DemoScenarioInfo on DemoScenario {
  String get label => switch (this) {
        DemoScenario.normal => 'Normal',
        DemoScenario.dry => 'Tanah kering',
        DemoScenario.rain => 'Hujan',
        DemoScenario.offline => 'Node offline',
      };
}
