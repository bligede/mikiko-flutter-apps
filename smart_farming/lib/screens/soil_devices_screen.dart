import 'package:cloud_firestore/cloud_firestore.dart';
import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../state/app_state.dart';

class SoilDevicesScreen extends StatefulWidget {
  const SoilDevicesScreen({super.key});
  @override
  State<SoilDevicesScreen> createState() => _SoilDevicesScreenState();
}

class _SoilDevicesScreenState extends State<SoilDevicesScreen> {
  final _code = TextEditingController();
  bool _busy = false;
  String? _message;
  @override
  void dispose() {
    _code.dispose();
    super.dispose();
  }

  Future<void> _pair() async {
    final state = context.read<AppState>();
    if (state.soilDevices == null) return;
    setState(() {
      _busy = true;
      _message = null;
    });
    try {
      // The catalog shown on the TFT must exist on the server first.
      state.notifyListeners();
      await state.synchronizeCloud();
      await state.soilDevices!.pair(_code.text);
      if (mounted) {
        setState(() {
          _code.clear();
          _message = 'Alat terpasang. Pilih kebun pada layar soil tester.';
        });
      }
    } on FormatException catch (error) {
      if (mounted) setState(() => _message = error.message);
    } on FirebaseException catch (error) {
      if (mounted) {
        setState(() => _message = error.code == 'permission-denied'
            ? 'Kode sudah dipakai, kedaluwarsa, atau alat masih terpasang pada akun lain. Periksa kode terbaru pada TFT.'
            : 'Pemasangan belum selesai. Periksa internet dan coba lagi.');
      }
    } catch (_) {
      if (mounted) {
        setState(() => _message =
            'Kebun belum tersinkron. Periksa internet dan coba lagi.');
      }
    } finally {
      if (mounted) setState(() => _busy = false);
    }
  }

  @override
  Widget build(BuildContext context) {
    final state = context.watch<AppState>();
    final service = state.soilDevices;
    return Scaffold(
      appBar: AppBar(title: const Text('Perangkat Soil Tester')),
      body: ListView(padding: const EdgeInsets.all(20), children: [
        const Icon(Icons.sensors, size: 64),
        const SizedBox(height: 16),
        Text('Kebun dan hasil alat dalam satu akun',
            style: Theme.of(context).textTheme.headlineSmall),
        const SizedBox(height: 12),
        const Text(
            'Hubungkan alat ke Wi-Fi dengan internet. Masukkan kode pemasangan yang muncul pada TFT. Daftar kebun dari aplikasi akan tersedia pada alat.'),
        const SizedBox(height: 16),
        if (service == null)
          const Text(
              'Firebase belum tersambung. Buka ulang aplikasi saat online untuk memasang alat.')
        else ...[
          TextField(
              controller: _code,
              enabled: !_busy,
              maxLength: 14,
              textCapitalization: TextCapitalization.characters,
              autocorrect: false,
              enableSuggestions: false,
              decoration: const InputDecoration(
                  labelText: 'Kode dari TFT',
                  hintText: 'ABCD EFGH 1234',
                  border: OutlineInputBorder()),
              onSubmitted: (_) => _busy ? null : _pair()),
          FilledButton.icon(
              onPressed: _busy ? null : _pair,
              icon: _busy
                  ? const SizedBox(
                      width: 18,
                      height: 18,
                      child: CircularProgressIndicator(strokeWidth: 2))
                  : const Icon(Icons.link),
              label: Text(_busy ? 'Memasang alat…' : 'Pasangkan alat')),
          if (_message != null)
            Padding(
                padding: const EdgeInsets.symmetric(vertical: 16),
                child: Text(_message!, key: const Key('pairing-message'))),
          const SizedBox(height: 20),
          Text('Alat terpasang', style: Theme.of(context).textTheme.titleLarge),
          StreamBuilder<QuerySnapshot<Map<String, dynamic>>>(
              stream: service.devices(),
              builder: (context, snapshot) {
                if (snapshot.hasError) {
                  return const Padding(
                      padding: EdgeInsets.all(12),
                      child: Text(
                          'Daftar alat belum dapat dimuat. Periksa internet.'));
                }
                if (!snapshot.hasData) {
                  return const Center(child: CircularProgressIndicator());
                }
                if (snapshot.data!.docs.isEmpty) {
                  return const Padding(
                      padding: EdgeInsets.symmetric(vertical: 16),
                      child: Text('Belum ada alat yang dipasangkan.'));
                }
                return Column(
                    children: snapshot.data!.docs
                        .map((doc) => Card(
                                child: ListTile(
                              leading: const Icon(Icons.sensors),
                              title: const Text('MIKIKO Soil Tester'),
                              subtitle: Text(doc.id,
                                  maxLines: 1, overflow: TextOverflow.ellipsis),
                              trailing: IconButton(
                                  tooltip: 'Lepas pemasangan',
                                  icon: const Icon(Icons.link_off),
                                  onPressed: () async {
                                    final agreed = await showDialog<bool>(
                                        context: context,
                                        builder: (context) => AlertDialog(
                                                title: const Text(
                                                    'Lepas pemasangan alat?'),
                                                content: const Text(
                                                    'Akses alat ke kebun dihentikan. Hasil yang sudah tersimpan tetap ada.'),
                                                actions: [
                                                  TextButton(
                                                      onPressed: () =>
                                                          Navigator.pop(
                                                              context, false),
                                                      child:
                                                          const Text('Batal')),
                                                  FilledButton(
                                                      onPressed: () =>
                                                          Navigator.pop(
                                                              context, true),
                                                      child:
                                                          const Text('Lepas'))
                                                ]));
                                    if (agreed == true) {
                                      try {
                                        await service.unpair(doc.id);
                                      } catch (_) {
                                        if (mounted) {
                                          setState(() => _message =
                                              'Belum berhasil melepas alat. Coba lagi.');
                                        }
                                      }
                                    }
                                  }),
                            )))
                        .toList());
              }),
        ],
        const SizedBox(height: 24),
        const Text(
            'Setelah memilih kebun pada alat: atur jumlah demplot → pilih demplot → tekan SW untuk mengukur. Hasil masuk ke riwayat Soil Tester pada kebun yang sama.'),
      ]),
    );
  }
}
