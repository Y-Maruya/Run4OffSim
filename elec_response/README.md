# AHCAL SiPM + ASIC response simulator

添付の ROOT/C++ digitizer をもとに、SiPM・SiPM gain・MIP/SPE・ASICをYAMLで設定し、
`True visible Edep / MIP → Assumed Edep / MIP` を計算します。
応答計算はC++、YAMLの検証・preset解決・実行はPythonです。
曲線生成にはROOTやyaml-cppは不要です。ROOTファイルの処理にはROOTが必要です。

## 1. 最初の実行

Linux / WSL、Python 3.9以上、C++17 compiler（g++など）を使用してください。

```bash
python3 -m pip install -r requirements.txt
python3 simulate.py configs/1315_h2.yaml
```

初回にC++エンジンを自動コンパイルします。以降はソース・コンパイル設定が変わらない限り再利用します。
生成先は実行したディレクトリの `results/` です。

- `1315_h2.response.csv`: 各True MIPでの応答平均・標準偏差・clip率など。
- `1315_h2.resolved.json`: preset解決後の全パラメータ、計算したrange、出典、モデルの仮定、元YAML。

`--output-dir` で出力先を指定できます。既存ファイルへの上書きには `--overwrite` が必要です。
YAMLの検証と解決だけなら `--resolve-only` を指定してください。

## 2. 変更する4つのパラメータ

```yaml
seed: 12345
mip:
  energy_mev: 0.4505
sipm:
  model: S14160-1315PS
  gain_electrons_per_pixel: 360000
  response_pe_per_mip: 13
  response_pe_per_mip_sigma: 0.8
  saturation:
    model: occupancy
asic:
  model: H2GCROC
  noise_fc: 0
  threshold_fc: 0
simulation:
  fluctuations: true
  curve:
    min_mip: 0.01
    max_mip: 2000
    points: 200
    samples_per_point: 3000
    spacing: log
```

| パラメータ | 意味 | 影響 |
|---|---|---|
| `sipm.model` | SiPM品種 | pixel数、容量、デフォルトgainを解決 |
| `sipm.gain_electrons_per_pixel` | 1 avalancheの電子数 | SPE電荷 `eG` |
| `sipm.response_pe_per_mip` | MIP/SPE = p.e./MIP | 入力MIPから平均primary detected p.e.への換算 |
| `sipm.response_pe_per_mip_sigma` | p.e./MIPのGaussian標準偏差（省略時0） | セルごとのlight yieldのばらつき |
| `asic.model` | ASIC品種 | 電荷上限のpreset / 容量依存モデル |

`response_pe_per_mip` は光学系・PDEを含んだ**低光量でのprimary detected p.e./MIP**です。
incident photon数ではありません。PDEを再度掛けません。
実機ではbias変更でgainとPDEが共に変わりますが、このコードでは独立scan入力です。
必要に応じ、測定したbias–gain–p.e./MIPの対応をconfigに設定してください。

scintillator厚を変更した場合、p.e./MIPだけでなく、その厚さの `mip.energy_mev` も変更してください。
これはセンサ応答のdigitizationで、検出器geometryや粒子輸送を変更するGeant4 simulationではありません。
入力エネルギーは**visible Edep**です。raw EdepにBirks quenchingを適用する処理は含みません。

## 3. モデル

`L = response_pe_per_mip`、`N = pixels` とすると、

```text
True MIP x
  → L_sample = max(0, Gaussian(L, response_pe_per_mip_sigma))
  → expected primary detected p.e. μ = x L_sample
  → fired pixels n
  → Qbefore = n × e G
  → Qnoisy = Qbefore + Gaussian(0, noise_fc)
  → Qafter = 0 if Qnoisy < threshold_fc,
             otherwise clamp(Qnoisy, 0, Qmax)
  → Assumed MIP = Qafter / (e G L)
```

`occupancy` のdeterministic応答は `n = N × (1 − exp(−μ/N))`。
`fluctuations: true` では `Binomial(N, 1 − exp(−μ/N))` を生成します。
これは一様なpixel照射にPoisson primary detectionsを割り当てたときの**厳密な占有pixel数分布**です。
単にPoissonの乱数を非線形式に代入する方法とは、平均・分散が異なります。

- `saturation.model: occupancy`: 瞬時照射、一様照射、pixel recoveryなし。
- `saturation.model: none`: SiPMは線形、fluctuationsが有効ならPoisson。
- `saturation.model: empirical`: 添付のp0–p4経験式。fluctuationsが有効ならPoisson → 元の経験式 → rounding。

`response_pe_per_mip_sigma` を0より大きくすると、各セルでp.e./MIPを1回サンプリングします。負の乱数値は0に丸めます。MIP換算の分母には設定した平均値 `L` を使います。
`fluctuations: false` でp.e./MIPのGaussian変動と光子統計を無効にします。設定した電子noiseは別途有効です。
完全なdeterministic実行には `noise_fc: 0` も設定してください。
CSVの `noiseless_assumed_mip` はnoise・光子統計なしの応答です。
閾値・clip付近では、これとMonte Carlo応答平均は一致しないことがあります。
`rms_assumed_mip` は平均まわりの標準偏差（母分散の分母n）です。

再構成は線形MIP calibrationです。SiPM saturationの逆補正は行いません。
従って、ASICに到達する前のpixel飽和もAssumed MIPの低下として残ります。

ASICは**電荷に校正済みの理想応答＋hard clipping**として扱います。
H2GCROCのADC/ToTの切替曲線、RADIOROC2のHG/LGおよび外部ADC、CALOROC1Bのgain switching、
各ASICの量子化や細かなnonlinearityは未実装です。
同じcharge上限に設定するとASIC間の違いはほぼ消えます。これはこの簡易モデルの仕様です。
`noise_fc` と `threshold_fc` はユーザーが決める入力値で、資料のnoiseやQminを自動的に閾値にしません。
crosstalk、afterpulse、dark count、timing、pileup、deadtimeも含みません。

## 4. Presetの根拠

`hardware.yaml` に数値・出典・扱いをまとめています。

| SiPM | Pixels | 容量 | Nominal gain |
|---|---:|---:|---:|
| S14160-1315PS | 7284 | 100 pF | 360000 |
| S14160-3015PS | 39984 | 530 pF | 360000 |
| S14160-6015PS | 159565 | 2200 pF | 360000 |

Hamamatsu公称値: https://www.hamamatsu.com/content/dam/hamamatsu-photonics/sites/documents/99_SALES_LIBRARY/ssd/s14160-1310ps_etc_kapd1070e.pdf

| ASIC | Qmaxのモデル | 扱い |
|---|---|---|
| H2GCROC | 320 pC | ADC + ToT公称full rangeを使用 |
| RADIOROC2 | 320.4353268 pC | 2000 p.e. at G=10^6 を電荷換算した値 |
| CALOROC1B | 560 pF: 190 pC、2.5 nF: 770 pC、10 nF: 3100 pC | 論文Table 1の回路simulation値 |

- H2GCROC: https://indico.cern.ch/event/1403486/contributions/6007260/attachments/2881120/5047493/CdLT_DRD4_19jun24.pdf
- RADIOROC2 datasheet v2: https://www.weeroc.com/~documents/products/radioroc/radioroc2-datasheet/?layout=file
- CALOROC1B: P. Dumas et al., JINST 20 (2025) P11024, https://doi.org/10.1088/1748-0221/20/11/P11024

RADIOROC2のcharge上限が別gain・別容量でも適用できることはモデル上の仮定です。
CALOROC1Bは前の説明の530 pFではなく、**論文Table 1では560 pF**に190 pCを示しています。
アンカー間は線形補間、560 pF未満 / 10 nF超は最寄りアンカーから容量比例の外挿です。
論文の設計対象は320 pF–10 nFです。この範囲外は `asic.allow_extrapolation: true` が必要です。
530 pFも直接のsimulationアンカーではなく、ここでは179.82 pCと推定します。
100 pFは33.93 pCの外挿となり、保証値ではありません。
全ての推定方法・外挿フラグ・警告をresolved configとROOT metadataに残します。
容量依存はASIC rangeの推定に使用しますが、SiPM capacitanceからnoise / pulse shapeは導出しません。

実測値を使う場合はpresetを明示的に上書きできます。

```yaml
asic:
  model: H2GCROC
  max_charge_pc: 200
  noise_fc: 20
  threshold_fc: 100
```

`model: custom` はSiPM / ASICとも利用可能です。`configs/custom.yaml` を参照してください。
CALOROC1Bのrange拡張設定も `max_charge_pc` で入力可能ですが、その際のresolution変更を自動計算する機能はありません。

## 5. 比較曲線

```bash
python3 simulate.py configs/1315_h2.yaml configs/3015_h2.yaml configs/3015_radioroc.yaml configs/3015_caloroc.yaml
python3 plot_response.py results/*.response.csv --output results/response.png
```

提供configのMIP/SPEはすべて13に合わせています。SiPMやASICを変えた影響を分離するためです。
`response_pe_per_mip: 20`、`50`などへ変更すれば、同じSiPM / ASICでlight yield scanができます。
`examples/` に実際に生成したCSV・resolved config・比較図を同梱しています。
100 pF CALOROC1Bの例は `1315_caloroc_extrapolated.yaml` に分けています。

## 6. ROOTデータのdigitization

ROOTをインストールし、その環境を有効にして `root-config` をPATHに入れてください。
yaml-cppは不要です。

```bash
python3 simulate.py --input sample.sim.root configs/1315_h2.yaml configs/3015_caloroc.yaml
```

生成例: `results/sample.1315_h2.digi.root` と対応するresolved JSON。
入力名に `sim` がちょうど1個ある場合は元コードと同じ置換方式を使用します。
それ以外の場合は `<input stem>.<config tag>.digi.root` です。
全configを事前検証します。同じconfig basenameによる出力名衝突はエラーです。
失敗した一時出力を完成ファイル名として残さないよう、成功後にファイルを移動します。

入力tree名は `treeEvt`。以下のbranch型を前提とします。

| Branch | 型 |
|---|---|
| EvtID | int |
| vecHcalCellID | vector<int> |
| vecAHCALLayer | vector<int> |
| vecAHCALCellX | vector<int> |
| vecAHCALCellY | vector<int> |
| vecHcalVisibleEdepCell | vector<double>, MeV |

元のtree branchをすべて保存したうえで、次を追加します。

| Branch | 単位 / 意味 |
|---|---|
| vecHcalTrueMIP | 入力visible energy / mip.energy_mev |
| vecHcalAssumedMIP | 最終再構成MIP |
| vecHcalSiPMPixels | 発火pixel数（empiricalでは有効avalanche数） |
| vecHcalChargeBeforeRangeFC | noise前のSiPM電荷、fC |
| vecHcalChargeNoisyFC | noiseを加えた電荷、fC |
| vecHcalChargeAfterRangeFC | threshold / clip後の電荷、fC |
| vecHcalEnergyBeforeRangeCell | ASIC処理前の線形換算energy、MeV |
| vecHcalDigiEnergyCell | 最終再構成energy、MeV |
| vecHcalClipped / vecHcalBelowThreshold | cellごとの状態、vector<int> |
| HcalEnergyBeforeRangeSum / HcalDigiEnergySum | 上記energyのイベント和、MeV |
| HcalClippedCellCount / HcalBelowThresholdCellCount | イベント内cell数 |

`Run4GeometryConfig` があればそのまま保存し、`DigitizationConfig` にresolved JSONをTObjStringとして保存します。
他のTTreeやヒストグラムなど、入力ファイル内の別オブジェクトはコピーしません。
既に同名digitization branchがある入力は二重digitizationを避けるためエラーです。
ROOT版も曲線版も同じ `response.hpp` を使用します。
C++標準乱数を使用するため、元のTRandom3とのbit単位の一致は意図していません。
同じbinary・seed・input順序で再現します。標準ライブラリが違う環境の乱数列一致は保証しません。

## 7. 添付の経験式を使用する場合

旧 `sipm.saturation` の `threshold_pixels, scale, p0, p1, p2, p3, p4` をコピーして、
`model: empirical` を追加してください。

```yaml
sipm:
  model: S14160-1315PS
  gain_electrons_per_pixel: 360000
  response_pe_per_mip: 13
  saturation:
    model: empirical
    threshold_pixels: 0
    scale: 1.0
    p0: 7284
    p1: 0.0
    p2: 0.0
    p3: 0.0
    p4: 0.0
```

上記係数は**構文例**で実測fitではありません。必ず自分の測定に基づく係数へ変更してください。
旧 `dynamic_range.max_charge_fc` は新 `asic.max_charge_pc` に移し、1000で割ってpCにしてください。
古いschemaそのままの自動読み込みは行いません。
経験式では元コード同様、threshold以下は線形、threshold超にfitを適用します。
ゼロ入力を安全に処理し、小さい入力には `expm1` を使います。
経験式の低信号slopeやthreshold位置での連続性はユーザーのfitに依存し、pixel recoveryを表す場合は物理pixel数を超えることもあります。

## 8. 検証

```bash
python3 tests/run_tests.py
```

この実行環境で検証済み: C++17 compile、低光量線形極限、pixel飽和、charge clipping、gain換算、
占有pixelの平均・分散、閾値、ゼロ入力、seed再現性、YAML validation、外挿拒否 / 許可、
CLIによるCSVとJSON出力、上書き防止。

**ROOTは作成環境に未導入のため、ROOT版はcompile / 実行未確認です。**
ROOTのある環境で次のsmoke testを実行できます。

```bash
g++ -std=c++17 tests/root_smoke.cpp $(root-config --cflags --libs) -o /tmp/ahcal_root_smoke
/tmp/ahcal_root_smoke make /tmp/ahcal_test.sim.root
python3 simulate.py --input /tmp/ahcal_test.sim.root configs/1315_h2.yaml --output-dir /tmp/ahcal_smoke
/tmp/ahcal_root_smoke check /tmp/ahcal_smoke/ahcal_test.1315_h2.digi.root
```
