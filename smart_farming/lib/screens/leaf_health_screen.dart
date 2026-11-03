import 'dart:convert';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:image_picker/image_picker.dart';
import 'package:provider/provider.dart';
import '../models/leaf_report.dart';
import '../services/leaf_ai_service.dart';
import '../state/app_state.dart';
import '../widgets/common.dart';

class LeafHealthScreen extends StatefulWidget {
  const LeafHealthScreen({super.key, this.service, this.pickImage});
  final LeafAiService? service;
  final Future<XFile?> Function(ImageSource)? pickImage;
  @override
  State<LeafHealthScreen> createState() => _LeafHealthScreenState();
}

class _LeafHealthScreenState extends State<LeafHealthScreen> {
  final _picker = ImagePicker();
  final _form = GlobalKey<FormState>();
  final _crop = TextEditingController();
  final _notes = TextEditingController();
  PreparedLeafImage? _photo;
  LeafReport? _report;
  String? _error;
  bool _busy = false, _preparing = false, _includeSoil = true;
  String _stage = 'Vegetatif';
  bool _initialized = false;

  @override
  void initState() {
    super.initState();
    if (widget.pickImage == null) _recover();
  }

  Future<void> _recover() async {
    try {
      final response = await _picker.retrieveLostData();
      if (response.files?.isNotEmpty == true && mounted) {
        await _load(response.files!.first);
      }
    } catch (_) {/* Platforms without lost-data support need no recovery. */}
  }

  @override
  void didChangeDependencies() {
    super.didChangeDependencies();
    if (!_initialized) {
      _crop.text = context.read<AppState>().selectedFarm.crop;
      _initialized = true;
    }
  }

  @override
  void dispose() {
    _crop.dispose();
    _notes.dispose();
    super.dispose();
  }

  Future<void> _load(XFile file) async {
    if (!mounted) return;
    setState(() {
      _preparing = true;
      _error = null;
      _report = null;
    });
    try {
      final photo = await (widget.service ?? LeafAiService())
          .prepareImage(await file.readAsBytes());
      if (mounted) setState(() => _photo = photo);
    } catch (_) {
      if (mounted) {
        setState(() =>
            _error = 'Foto tidak dapat dibaca. Pilih JPEG/PNG maksimal 12 MB.');
      }
    } finally {
      if (mounted) setState(() => _preparing = false);
    }
  }

  Future<void> _pick(ImageSource source) async {
    if (_preparing || _busy) return;
    setState(() => _preparing = true);
    try {
      final file = await (widget.pickImage?.call(source) ??
          _picker.pickImage(
              source: source,
              maxWidth: 1600,
              maxHeight: 1600,
              imageQuality: 85));
      if (file != null) await _load(file);
    } on PlatformException {
      if (mounted) {
        setState(() => _error =
            'Kamera atau galeri belum dapat diakses. Periksa izin aplikasi di pengaturan smartphone.');
      }
    } catch (_) {
      if (mounted) {
        setState(() => _error =
            'Foto belum dapat dipilih. Coba kamera atau galeri kembali.');
      }
    } finally {
      if (mounted) setState(() => _preparing = false);
    }
  }

  Future<void> _analyze() async {
    if (_photo == null || _busy || !(_form.currentState?.validate() ?? false)) {
      return;
    }
    final state = context.read<AppState>();
    final soil = _includeSoil && state.measurements.isNotEmpty
        ? state.measurements.first
        : null;
    setState(() {
      _busy = true;
      _error = null;
      _report = null;
    });
    try {
      final report = await (widget.service ?? LeafAiService()).analyze(
          photo: _photo!,
          farmId: state.selectedFarm.id,
          crop: _crop.text.trim(),
          stage: _stage,
          notes: _notes.text.trim(),
          soil: soil);
      state.addLeafReport(report);
      if (mounted) setState(() => _report = report);
    } on LeafAnalysisException catch (error) {
      if (mounted) setState(() => _error = error.message);
    } catch (_) {
      if (mounted) {
        setState(() => _error =
            'Analisis belum berhasil. Foto tetap tersedia untuk dicoba kembali.');
      }
    } finally {
      if (mounted) setState(() => _busy = false);
    }
  }

  @override
  Widget build(BuildContext context) {
    final state = context.watch<AppState>();
    final c = Theme.of(context).colorScheme;
    final locked = _busy || _preparing;
    return Scaffold(
        appBar: AppBar(title: const Text('Kesehatan Tanaman')),
        body: ListView(padding: const EdgeInsets.all(20), children: [
          AppCard(
              color: c.primaryContainer,
              child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Icon(Icons.local_florist_outlined,
                        size: 38, color: c.onPrimaryContainer),
                    const SizedBox(height: 12),
                    Text('Kenali tanda pada daun.',
                        style: Theme.of(context)
                            .textTheme
                            .headlineSmall
                            ?.copyWith(color: c.onPrimaryContainer)),
                    const SizedBox(height: 8),
                    Text(
                        'Foto daun, pahami gejalanya, tentukan langkah perawatan.',
                        style: TextStyle(color: c.onPrimaryContainer)),
                  ])),
          const SizedBox(height: 20),
          const SectionHeader('Foto daun',
              subtitle: 'Cahaya alami, fokus tajam, dan gejala terlihat dekat'),
          if (_photo != null)
            ClipRRect(
                borderRadius: BorderRadius.circular(18),
                child: Image.memory(_photo!.bytes,
                    height: 240,
                    width: double.infinity,
                    fit: BoxFit.contain,
                    semanticLabel: 'Foto daun yang akan dianalisis'))
          else
            AppCard(
                child: SizedBox(
                    height: 140,
                    child: Center(
                        child:
                            Column(mainAxisSize: MainAxisSize.min, children: [
                      Icon(Icons.add_a_photo_outlined,
                          size: 44, color: c.primary),
                      const SizedBox(height: 12),
                      const Text('Ambil foto atau pilih dari galeri'),
                    ])))),
          const SizedBox(height: 12),
          Wrap(spacing: 10, runSpacing: 8, children: [
            FilledButton.icon(
                onPressed: locked ? null : () => _pick(ImageSource.camera),
                icon: const Icon(Icons.camera_alt_outlined),
                label: const Text('Ambil foto daun')),
            OutlinedButton.icon(
                onPressed: locked ? null : () => _pick(ImageSource.gallery),
                icon: const Icon(Icons.photo_library_outlined),
                label: const Text('Galeri')),
          ]),
          if (_preparing)
            const Padding(
                padding: EdgeInsets.symmetric(vertical: 12),
                child: LinearProgressIndicator()),
          const SizedBox(height: 18),
          AppCard(
              child: Form(
                  key: _form,
                  child: Column(children: [
                    TextFormField(
                        controller: _crop,
                        enabled: !locked,
                        maxLength: 100,
                        decoration:
                            const InputDecoration(labelText: 'Jenis tanaman'),
                        validator: (v) => v == null || v.trim().isEmpty
                            ? 'Isi jenis tanaman'
                            : null),
                    const SizedBox(height: 12),
                    DropdownButtonFormField<String>(
                        initialValue: _stage,
                        isExpanded: true,
                        decoration: const InputDecoration(
                            labelText: 'Fase pertumbuhan'),
                        items: [
                          'Persemaian',
                          'Vegetatif',
                          'Berbunga',
                          'Berbuah',
                          'Tidak diketahui'
                        ]
                            .map((v) =>
                                DropdownMenuItem(value: v, child: Text(v)))
                            .toList(),
                        onChanged:
                            locked ? null : (v) => setState(() => _stage = v!)),
                    const SizedBox(height: 16),
                    TextFormField(
                        controller: _notes,
                        enabled: !locked,
                        maxLength: 500,
                        maxLines: 3,
                        decoration: const InputDecoration(
                            labelText: 'Gejala dan kondisi lapangan (opsional)',
                            hintText:
                                'Sejak kapan, daun tua/muda, sebaran gejala, kondisi air…')),
                    SwitchListTile(
                        contentPadding: EdgeInsets.zero,
                        value: _includeSoil,
                        title: const Text('Sertakan hasil soil tester terbaru'),
                        subtitle: Text(state.measurements.isEmpty
                            ? 'Belum ada hasil pengukuran'
                            : '${state.measurements.first.plot} • ${state.measurements.first.quality == 'simulated' ? 'data simulasi ditandai sebagai simulasi' : 'kualitas: ${state.measurements.first.quality}'}'),
                        onChanged: locked || state.measurements.isEmpty
                            ? null
                            : (v) => setState(() => _includeSoil = v)),
                    const SizedBox(height: 8),
                    const Text(
                        'Foto dan konteks tanaman dikirim ke Gemini melalui Firebase untuk analisis. Hasil adalah dugaan berdasarkan foto, bukan diagnosis pasti.'),
                    const SizedBox(height: 16),
                    SizedBox(
                        width: double.infinity,
                        child: FilledButton.icon(
                            onPressed:
                                locked || _photo == null ? null : _analyze,
                            icon: _busy
                                ? const SizedBox(
                                    width: 18,
                                    height: 18,
                                    child: CircularProgressIndicator(
                                        strokeWidth: 2))
                                : const Icon(Icons.auto_awesome_outlined),
                            label: Text(_busy
                                ? 'Menganalisis foto…'
                                : 'Kirim foto & analisis AI'))),
                  ]))),
          if (_error != null)
            Padding(
                padding: const EdgeInsets.only(top: 16),
                child: AppCard(
                    color: c.errorContainer,
                    child: Text(_error!,
                        style: TextStyle(color: c.onErrorContainer)))),
          if (_report != null) ...[
            const SizedBox(height: 20),
            LeafReportCard(report: _report!)
          ],
          const SizedBox(height: 26),
          SectionHeader('Riwayat pemeriksaan',
              subtitle:
                  '${state.leafReports.length} laporan pada lahan ini • hingga 50 laporan terbaru di semua lahan'),
          for (final report in state.leafReports)
            Padding(
                padding: const EdgeInsets.only(bottom: 12),
                child: AppCard(
                    onTap: () => Navigator.of(context).push(MaterialPageRoute<
                            void>(
                        builder: (_) => Scaffold(
                            appBar: AppBar(
                                title: const Text('Hasil Pemeriksaan Daun')),
                            body: ListView(
                                padding: const EdgeInsets.all(20),
                                children: [
                                  LeafReportCard(report: report),
                                  const SizedBox(height: 20),
                                  OutlinedButton.icon(
                                      icon: const Icon(Icons.delete_outline),
                                      label: const Text('Hapus laporan'),
                                      onPressed: () {
                                        state.deleteLeafReport(report.id);
                                        Navigator.of(context).pop();
                                      })
                                ])))),
                    child: Row(children: [
                      if (report.thumbnailBase64.isNotEmpty)
                        ClipRRect(
                            borderRadius: BorderRadius.circular(12),
                            child: Image.memory(
                                base64Decode(report.thumbnailBase64),
                                width: 54,
                                height: 62,
                                fit: BoxFit.cover,
                                errorBuilder: (context, error, stack) =>
                                    const Icon(Icons.eco_outlined))),
                      const SizedBox(width: 12),
                      Expanded(
                          child: Column(
                              crossAxisAlignment: CrossAxisAlignment.start,
                              children: [
                            Text(report.statusLabel,
                                style: const TextStyle(
                                    fontWeight: FontWeight.w700)),
                            Text(
                                '${report.crop} • ${kDateTimeFormat.format(report.time)}',
                                style: Theme.of(context).textTheme.bodySmall),
                          ])),
                      const Icon(Icons.chevron_right),
                    ]))),
          if (state.leafReports.isEmpty)
            const AppCard(
                child: Text(
                    'Laporan akan tersimpan setelah analisis AI berhasil.')),
        ]));
  }
}

class LeafReportCard extends StatelessWidget {
  const LeafReportCard({super.key, required this.report});
  final LeafReport report;
  @override
  Widget build(BuildContext context) {
    final c = Theme.of(context).colorScheme;
    final confidence = {
      'low': 'rendah',
      'medium': 'sedang',
      'high': 'tinggi'
    }[report.confidence];
    return AppCard(
        child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
      if (report.thumbnailBase64.isNotEmpty)
        Padding(
            padding: const EdgeInsets.only(bottom: 16),
            child: ClipRRect(
                borderRadius: BorderRadius.circular(12),
                child: Image.memory(base64Decode(report.thumbnailBase64),
                    width: double.infinity,
                    height: 180,
                    fit: BoxFit.contain,
                    errorBuilder: (context, error, stack) =>
                        const SizedBox.shrink()))),
      Text(report.statusLabel,
          style: Theme.of(context)
              .textTheme
              .titleLarge
              ?.copyWith(color: c.primary, fontWeight: FontWeight.w700)),
      const SizedBox(height: 8),
      Text(report.summary),
      const SizedBox(height: 12),
      Text('Keyakinan penilaian AI: $confidence • bukan ukuran akurasi'),
      if (report.needsRetake)
        const Padding(
            padding: EdgeInsets.only(top: 12),
            child: Text(
                'Ambil ulang foto daun yang jelas sebelum menyimpulkan kondisi tanaman.')),
      if (report.observations.isNotEmpty) ...[
        const SizedBox(height: 20),
        const SectionHeader('Gejala yang terlihat'),
        for (final item in report.observations)
          Padding(
              padding: const EdgeInsets.only(bottom: 8),
              child: Text('• $item')),
      ],
      if (report.possibilities.isNotEmpty) ...[
        const SizedBox(height: 16),
        const SectionHeader('Dugaan yang perlu diperiksa'),
        for (final item in report.possibilities)
          Padding(
              padding: const EdgeInsets.only(bottom: 12),
              child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text(item.name,
                        style: const TextStyle(fontWeight: FontWeight.w700)),
                    const SizedBox(height: 4),
                    Text(item.evidence),
                  ])),
      ],
      const SizedBox(height: 16),
      const SectionHeader('Rekomendasi perawatan'),
      for (final action in report.actions)
        Padding(
            padding: const EdgeInsets.only(bottom: 10),
            child: Text('• $action')),
      const SizedBox(height: 16),
      const SectionHeader('Pemeriksaan lanjutan'),
      for (final item in report.followUp)
        Padding(
            padding: const EdgeInsets.only(bottom: 10), child: Text('• $item')),
      const Divider(height: 28),
      Text('Gemini • ${report.crop} • ${kDateTimeFormat.format(report.time)}',
          style: Theme.of(context).textTheme.bodySmall),
      const SizedBox(height: 8),
      const Text(
          'Konfirmasikan dugaan dengan pemeriksaan lapangan atau pendamping pertanian sebelum menentukan penanganan kimia.'),
    ]));
  }
}
