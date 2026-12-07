import 'dart:convert';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:http/http.dart' as http;
import 'package:url_launcher/url_launcher.dart';

void main() {
  runApp(const ArabicYouTubeSearchApp());
}

class ArabicYouTubeSearchApp extends StatelessWidget {
  const ArabicYouTubeSearchApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      debugShowCheckedModeBanner: false,
      title: 'باحث الشروحات العربية',
      theme: ThemeData(
        colorScheme: ColorScheme.fromSeed(seedColor: Colors.red.shade700),
        useMaterial3: true,
      ),
      home: const Directionality(
        textDirection: TextDirection.rtl,
        child: SearchPage(),
      ),
    );
  }
}

class VideoEntry {
  final String id;
  final String title;
  final String channel;
  final String publishedAt;
  final String thumbnail;

  VideoEntry({
    required this.id,
    required this.title,
    required this.channel,
    required this.publishedAt,
    required this.thumbnail,
  });
}

class SearchPage extends StatefulWidget {
  const SearchPage({super.key});

  @override
  State<SearchPage> createState() => _SearchPageState();
}

class _SearchPageState extends State<SearchPage> {
  static const String apiKey = 'AIzaSyCVL9FHEhk8DZ4uy0PkvMBW986S0IYMXnY';

  final TextEditingController _controller = TextEditingController();
  final List<VideoEntry> _results = [];
  final Set<String> _seenIds = {};

  bool _loading = false;
  bool _arabicOnly = true;
  bool _titleOnly = true;
  String _status = 'اكتب العنوان الدقيق للشرح العربي';

  bool _hasArabic(String s) => RegExp(r'[\u0600-\u06FF]').hasMatch(s);

  String _normalize(String s) {
    return s
        .toLowerCase()
        .replaceAll(RegExp(r'[\u064B-\u065F\u0670]'), '')
        .replaceAll(RegExp(r'[أإآٱ]'), 'ا')
        .replaceAll('ى', 'ي')
        .replaceAll('ة', 'ه')
        .replaceAll(RegExp(r'\s+'), ' ')
        .trim();
  }

  String _decodeHtml(String s) {
    return s
        .replaceAll('&quot;', '"')
        .replaceAll('&#39;', "'")
        .replaceAll('&amp;', '&');
  }

  Future<void> _search() async {
    final raw = _controller.text.trim();
    if (raw.isEmpty) return;

    setState(() {
      _loading = true;
      _results.clear();
      _seenIds.clear();
      _status = 'جاري البحث المطابق عن "$raw" ...';
    });

    final queries = raw
        .split(',')
        .map((e) => e.trim())
        .where((e) => e.isNotEmpty)
        .toList();

    int fetched = 0;

    try {
      for (final q in queries) {
        final uri = Uri.https('www.googleapis.com', '/youtube/v3/search', {
          'part': 'snippet',
          'q': '"$q"',
          'type': 'video',
          'maxResults': '50',
          'relevanceLanguage': 'ar',
          'key': apiKey,
        });

        final res = await http.get(uri);
        if (res.statusCode != 200) {
          throw Exception('رمز الخطأ ${res.statusCode}');
        }

        final data = jsonDecode(res.body);
        final items = (data['items'] as List?) ?? [];
        fetched += items.length;

        final target = _normalize(q);

        for (final item in items) {
          final id = item['id']?['videoId'] as String?;
          if (id == null || _seenIds.contains(id)) continue;

          final snippet = item['snippet'] ?? {};
          final title = _decodeHtml((snippet['title'] ?? '').toString());
          final desc = _decodeHtml((snippet['description'] ?? '').toString());

          if (_arabicOnly && !_hasArabic(title)) continue;

          final normTitle = _normalize(title);
          final normDesc = _normalize(desc);

          final matched = _titleOnly
              ? normTitle.contains(target)
              : (normTitle.contains(target) || normDesc.contains(target));

          if (!matched) continue;

          _seenIds.add(id);
          _results.add(
            VideoEntry(
              id: id,
              title: title,
              channel: snippet['channelTitle'] ?? 'غير معروف',
              publishedAt: (snippet['publishedAt'] ?? '').toString().split('T').first,
              thumbnail: snippet['thumbnails']?['medium']?['url'] ?? '',
            ),
          );
        }
      }

      setState(() {
        _loading = false;
        _status = _results.isEmpty
            ? 'تم فحص $fetched نتيجة ولم يطابق أي عنوان عربي النص "$raw" بحذافيره.'
            : 'تم العثور على ${_results.length} نتيجة مطابقة حرفياً (من أصل $fetched).';
      });
    } catch (e) {
      setState(() {
        _loading = false;
        _status = 'خطأ أثناء البحث: $e';
      });
    }
  }

  Future<void> _openVideo(String id) async {
    final uri = Uri.parse('https://www.youtube.com/watch?v=$id');
    await launchUrl(uri, mode: LaunchMode.externalApplication);
  }

  void _copyAll() {
    if (_results.isEmpty) return;
    final text = _results
        .map((v) => '${v.title}\nhttps://www.youtube.com/watch?v=${v.id}')
        .join('\n\n');
    Clipboard.setData(ClipboardData(text: text));
    ScaffoldMessenger.of(context).showSnackBar(
      const SnackBar(content: Text('تم نسخ جميع الروابط المطابقة')),
    );
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: const Text('شروحات عربية - نص دقيق'),
        actions: [
          if (_results.isNotEmpty)
            IconButton(
              icon: const Icon(Icons.copy_all),
              onPressed: _copyAll,
            ),
        ],
      ),
      body: Padding(
        padding: const EdgeInsets.all(12),
        child: Column(
          children: [
            TextField(
              controller: _controller,
              onSubmitted: (_) => _search(),
              decoration: InputDecoration(
                labelText: 'اكتب العنوان الدقيق (أو عدة عناوين بفاصلة ,)',
                border: const OutlineInputBorder(),
                suffixIcon: IconButton(
                  icon: const Icon(Icons.search),
                  onPressed: _search,
                ),
              ),
            ),
            SwitchListTile(
              contentPadding: EdgeInsets.zero,
              title: const Text('شروحات بعناوين عربية فقط'),
              value: _arabicOnly,
              onChanged: (v) => setState(() => _arabicOnly = v),
            ),
            SwitchListTile(
              contentPadding: EdgeInsets.zero,
              title: const Text('مطابقة النص في العنوان فقط'),
              value: _titleOnly,
              onChanged: (v) => setState(() => _titleOnly = v),
            ),
            SizedBox(
              width: double.infinity,
              child: FilledButton.icon(
                onPressed: _isLoading ? null : _search,
                icon: const Icon(Icons.manage_search),
                label: const Text('بحث دقيق'),
              ),
            ),
            const SizedBox(height: 8),
            Text(_status, style: const TextStyle(fontSize: 13)),
            if (_isLoading)
              const Padding(
                padding: EdgeInsets.symmetric(vertical: 8),
                child: LinearProgressIndicator(),
              ),
            const SizedBox(height: 8),
            Expanded(
              child: ListView.builder(
                itemCount: _results.length,
                itemBuilder: (context, index) {
                  final v = _results[index];
                  return Card(
                    child: ListTile(
                      leading: v.thumbnail.isNotEmpty
                          ? Image.network(v.thumbnail, width: 96, fit: BoxFit.cover)
                          : const Icon(Icons.ondemand_video),
                      title: Text(v.title, maxLines: 2, overflow: TextOverflow.ellipsis),
                      subtitle: Text('${v.channel} • ${v.publishedAt}'),
                      onTap: () => _openVideo(v.id),
                    ),
                  );
                },
              ),
            ),
          ],
        ),
      ),
    );
  }
}
