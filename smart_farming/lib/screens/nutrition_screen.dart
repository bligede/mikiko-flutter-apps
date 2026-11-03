import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../models/nutrition.dart';
import '../models/soil_measurement.dart';
import '../services/nutrition_service.dart';
import '../state/app_state.dart';
import '../widgets/common.dart';

class NutritionScreen extends StatefulWidget {
  const NutritionScreen({super.key, this.measurement});
  final SoilMeasurement? measurement;
  @override
  State<NutritionScreen> createState() => _NutritionScreenState();
}

class _NutritionScreenState extends State<NutritionScreen> {
  final _targetForm = GlobalKey<FormState>();
  final _doseForm = GlobalKey<FormState>();
  final _area = TextEditingController();
  final _requirement = TextEditingController();
  final _grade = TextEditingController(text: '46');
  List<TextEditingController>? _fields;
  NutritionTargets? _targets;
  String? _measurementId;
  String _nutrient = 'N';
  double? _dose;

  @override
  void didChangeDependencies() {
    super.didChangeDependencies();
    if (_targets != null) return;
    _targets = context.read<AppState>().nutritionTargets;
    final t = _targets!;
    _fields = [t.n, t.p, t.k, t.phMin, t.phMax, t.ecMax]
        .map((v) => TextEditingController(text: v.toString()))
        .toList();
    _measurementId = widget.measurement?.id;
  }

  @override
  void dispose() {
    for (final f in _fields ?? <TextEditingController>[]) {
      f.dispose();
    }
    _area.dispose();
    _requirement.dispose();
    _grade.dispose();
    super.dispose();
  }

  double _number(TextEditingController field) =>
      double.parse(field.text.replaceAll(',', '.'));
  String? _validate(String? value, {bool zero = false, double? maximum}) {
    final n = double.tryParse((value ?? '').replaceAll(',', '.'));
    return n == null ||
            !n.isFinite ||
            (zero ? n < 0 : n <= 0) ||
            (maximum != null && n > maximum)
        ? 'Isi angka ${zero ? '0 atau lebih' : 'lebih dari 0'}${maximum == null ? '' : ', maks. $maximum'}'
        : null;
  }

  Widget _input(String label, TextEditingController controller,
          {bool zero = false, double? max}) =>
      Padding(
          padding: const EdgeInsets.only(bottom: 12),
          child: TextFormField(
              controller: controller,
              keyboardType:
                  const TextInputType.numberWithOptions(decimal: true),
              decoration: InputDecoration(labelText: label),
              onChanged: (_) {
                if (_dose != null) setState(() => _dose = null);
              },
              validator: (v) => _validate(v, zero: zero, maximum: max)));

  @override
  Widget build(BuildContext context) {
    final state = context.watch<AppState>();
    final available = state.measurements;
    final matching = available.where((m) => m.id == _measurementId);
    final measurement = matching.isNotEmpty
        ? matching.first
        : widget.measurement ?? (available.isEmpty ? null : available.first);
    final targets = _targets!;
    NutritionAssessment? assessment;
    if (measurement != null) {
      try {
        assessment = NutritionService.assess(measurement, targets);
      } on ArgumentError {/* Show validation state below. */}
    }
    final c = Theme.of(context).colorScheme;
    return Scaffold(
        appBar: AppBar(title: const Text('Rekomendasi Nutrisi')),
        body: ListView(padding: const EdgeInsets.all(20), children: [
          AppCard(
              color: c.primaryContainer,
              child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Icon(Icons.compost_outlined,
                        size: 36, color: c.onPrimaryContainer),
                    const SizedBox(height: 12),
                    Text('Nutrisi sesuai kondisi tanah.',
                        style: Theme.of(context)
                            .textTheme
                            .headlineSmall
                            ?.copyWith(color: c.onPrimaryContainer)),
                    const SizedBox(height: 8),
                    Text(
                        '${state.selectedFarm.crop} • ${state.selectedFarm.name}',
                        style: TextStyle(color: c.onPrimaryContainer)),
                  ])),
          const SizedBox(height: 20),
          if (measurement == null)
            const AppCard(
                child: Text(
                    'Belum ada hasil soil tester. Lakukan pengukuran terlebih dahulu.'))
          else ...[
            DropdownButtonFormField<String>(
                key: ValueKey(measurement.id),
                initialValue: measurement.id,
                isExpanded: true,
                decoration:
                    const InputDecoration(labelText: 'Hasil soil tester'),
                items: (available.any((m) => m.id == measurement.id)
                        ? available
                        : [measurement, ...available])
                    .map((m) => DropdownMenuItem(
                        value: m.id,
                        child: Text(
                            '${m.displayPlot} / ${m.point} • ${kDateTimeFormat.format(m.time)}',
                            overflow: TextOverflow.ellipsis)))
                    .toList(),
                onChanged: (id) => setState(() => _measurementId = id)),
            const SizedBox(height: 12),
            Wrap(spacing: 8, runSpacing: 6, children: [
              Chip(
                  label: Text(measurement.quality == 'simulated'
                      ? 'Pratinjau • data simulasi'
                      : 'Sumber: ${measurement.quality}')),
              Chip(
                  label: Text(targets.isExample
                      ? 'Target contoh'
                      : 'Target pembanding Anda')),
            ]),
            const SizedBox(height: 12),
            AppCard(
                child: Column(children: [
              if (!measurement.canRecommend)
                const Text(
                    'Rekomendasi menunggu satuan sensor tervalidasi dan pengukuran 7-in-1 lengkap.')
              else ...[
                InfoRow('pH', measurement.ph.toStringAsFixed(2)),
                InfoRow('EC', '${measurement.ec.toStringAsFixed(0)} µS/cm'),
                InfoRow('Kelembapan',
                    '${measurement.moisture.toStringAsFixed(1)} %'),
              ],
            ])),
            const SizedBox(height: 20),
            const SectionHeader('Indikasi kebutuhan hara',
                subtitle:
                    'Perbandingan dengan target yang dipilih, bukan dosis pupuk'),
            if (assessment == null)
              const AppCard(
                  child: Text(
                      'Data pengukuran tidak valid. Periksa kembali hasil soil tester.'))
            else ...[
              for (final advice in assessment.nutrients)
                Padding(
                    padding: const EdgeInsets.only(bottom: 10),
                    child: AppCard(
                        child: Column(
                            crossAxisAlignment: CrossAxisAlignment.start,
                            children: [
                          Text(advice.name,
                              style:
                                  const TextStyle(fontWeight: FontWeight.w700)),
                          const SizedBox(height: 8),
                          Text(
                              '${advice.observed.toStringAsFixed(0)} mg/kg • target ${advice.target.toStringAsFixed(0)} mg/kg'),
                          const SizedBox(height: 8),
                          Text(advice.label,
                              style: TextStyle(
                                  color: advice.below ? c.tertiary : c.primary,
                                  fontWeight: FontWeight.w600)),
                        ]))),
              const SizedBox(height: 12),
              SectionHeader(assessment.holdFertilizer
                  ? 'Prioritas: periksa EC'
                  : 'Rekomendasi tindakan'),
              AppCard(
                  child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                    for (final action in assessment.actions)
                      Padding(
                          padding: const EdgeInsets.only(bottom: 14),
                          child: Text('• $action')),
                  ])),
            ],
          ],
          const SizedBox(height: 18),
          AppCard(
              child: ExpansionTile(
                  tilePadding: EdgeInsets.zero,
                  title: const Text('Atur target pembanding'),
                  subtitle:
                      const Text('Sesuaikan dengan lahan dan metode pengujian'),
                  children: [
                Form(
                    key: _targetForm,
                    child: Column(children: [
                      const Text(
                          'Angka awal adalah contoh untuk demonstrasi. Kategori uji tanah berbeda menurut tanaman, metode ekstraksi, dan kondisi lahan.'),
                      const SizedBox(height: 14),
                      for (var i = 0; i < 6; i++)
                        _input(
                            [
                              'Target N (mg/kg)',
                              'Target P (mg/kg)',
                              'Target K (mg/kg)',
                              'pH minimum',
                              'pH maksimum',
                              'Ambang pemantauan EC (µS/cm)'
                            ][i],
                            _fields![i],
                            zero: i == 3,
                            max: i == 3 || i == 4 ? 14 : null),
                      FilledButton(
                          onPressed: () {
                            if (!(_targetForm.currentState?.validate() ??
                                false)) {
                              return;
                            }
                            final v = _fields!.map(_number).toList();
                            final t = NutritionTargets(
                                n: v[0],
                                p: v[1],
                                k: v[2],
                                phMin: v[3],
                                phMax: v[4],
                                ecMax: v[5],
                                isExample: false);
                            if (!t.isValid) {
                              ScaffoldMessenger.of(context).showSnackBar(
                                  const SnackBar(
                                      content: Text(
                                          'pH minimum harus lebih kecil dari maksimum.')));
                              return;
                            }
                            state.setNutritionTargets(t);
                            setState(() => _targets = t);
                            ScaffoldMessenger.of(context).showSnackBar(
                                const SnackBar(
                                    content:
                                        Text('Target pembanding disimpan.')));
                          },
                          child: const Text('Terapkan target')),
                    ]))
              ])),
          const SizedBox(height: 18),
          AppCard(
              child: ExpansionTile(
                  tilePadding: EdgeInsets.zero,
                  title: const Text('Kalkulator jumlah pupuk'),
                  subtitle:
                      const Text('Dari kebutuhan hara yang sudah ditetapkan'),
                  children: [
                Form(
                    key: _doseForm,
                    child: Column(
                        crossAxisAlignment: CrossAxisAlignment.start,
                        children: [
                          const Text(
                              'Masukkan kebutuhan hara dari rencana pemupukan atau rekomendasi uji tanah. Nilai ini bukan angka NPK mg/kg dari probe. Hasil adalah jumlah produk total untuk luas tersebut; jadwal, pembagian aplikasi, dan efisiensi mengikuti rencana budidaya.'),
                          const SizedBox(height: 14),
                          DropdownButtonFormField<String>(
                              initialValue: _nutrient,
                              decoration: const InputDecoration(
                                  labelText: 'Basis hara pada label pupuk'),
                              items: ['N', 'P₂O₅', 'K₂O']
                                  .map((v) => DropdownMenuItem(
                                      value: v, child: Text(v)))
                                  .toList(),
                              onChanged: (v) => setState(() {
                                    _nutrient = v!;
                                    _dose = null;
                                    _grade.text = v == 'N'
                                        ? '46'
                                        : v == 'P₂O₅'
                                            ? '36'
                                            : '60';
                                  })),
                          const SizedBox(height: 14),
                          _input('Kebutuhan $_nutrient dari rencana (kg/ha)',
                              _requirement,
                              zero: true),
                          _input('Luas yang akan dipupuk (m²)', _area),
                          _input('Kadar $_nutrient sesuai kemasan (%)', _grade,
                              max: 100),
                          FilledButton.icon(
                              icon: const Icon(Icons.calculate_outlined),
                              label: const Text('Hitung jumlah produk'),
                              onPressed: () {
                                if (!(_doseForm.currentState?.validate() ??
                                    false)) {
                                  return;
                                }
                                setState(() => _dose =
                                    NutritionService.fertilizerKg(
                                        nutrientKgHa: _number(_requirement),
                                        areaM2: _number(_area),
                                        gradePercent: _number(_grade)));
                              }),
                          if (_dose != null)
                            Padding(
                                padding:
                                    const EdgeInsets.symmetric(vertical: 16),
                                child: Text(
                                    '${_dose!.toStringAsFixed(2)} kg produk pupuk',
                                    style: Theme.of(context)
                                        .textTheme
                                        .titleLarge)),
                          const SizedBox(height: 12),
                          const Text(
                              'P dan K pada label pupuk memakai basis P₂O₅ dan K₂O, berbeda dari P/K elemental pada data tanah. Jangan menggantikan satuannya langsung.'),
                        ]))
              ])),
          const SizedBox(height: 20),
        ]));
  }
}
