class NutritionTargets {
  const NutritionTargets(
      {this.n = 80,
      this.p = 30,
      this.k = 120,
      this.phMin = 6,
      this.phMax = 7,
      this.ecMax = 2000,
      this.isExample = true});
  final double n, p, k, phMin, phMax, ecMax;
  final bool isExample;
  bool get isValid =>
      [n, p, k, ecMax].every((v) => v.isFinite && v > 0) &&
      phMin.isFinite &&
      phMax.isFinite &&
      phMin >= 0 &&
      phMax <= 14 &&
      phMin < phMax;
  Map<String, dynamic> toJson() => {
        'n': n,
        'p': p,
        'k': k,
        'phMin': phMin,
        'phMax': phMax,
        'ecMax': ecMax,
        'isExample': isExample
      };
  factory NutritionTargets.fromJson(Map<String, dynamic> j) => NutritionTargets(
      n: (j['n'] as num).toDouble(),
      p: (j['p'] as num).toDouble(),
      k: (j['k'] as num).toDouble(),
      phMin: (j['phMin'] as num).toDouble(),
      phMax: (j['phMax'] as num).toDouble(),
      ecMax: (j['ecMax'] as num).toDouble(),
      isExample: j['isExample'] != false);
}

class NutrientAdvice {
  const NutrientAdvice(this.name, this.observed, this.target, this.source);
  final String name, source;
  final double observed, target;
  bool get below => observed < target;
  bool get above => observed > target;
  String get label => below
      ? 'Di bawah target'
      : above
          ? 'Di atas target'
          : 'Sesuai target';
}

class NutritionAssessment {
  const NutritionAssessment(
      {required this.nutrients,
      required this.actions,
      required this.holdFertilizer,
      required this.isPreview});
  final List<NutrientAdvice> nutrients;
  final List<String> actions;
  final bool holdFertilizer, isPreview;
}
