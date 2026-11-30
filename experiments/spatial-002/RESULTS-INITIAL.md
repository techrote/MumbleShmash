# Initial exact-head hosted evidence (retained negative adaptive result)

Application 28503fe8c4a8206f63573a1addabcf18f793880c, tree 97021596018cd5fc1d3a3c1a7ed0076dd4751fa2. [Run 46326569969](https://github.com/techrote/MumbleShmash/actions/runs/46326569969) Linux, Windows, ASan+UBSan and canonical parity PASS 4/4; [reference smoke 46326569859](https://github.com/techrote/MumbleShmash/actions/runs/46326569859) PASS 3/3. This is earlier evidence, not v2 qualification.

Each OS: 1328 rows, 216 training arm rows, 1080 holdout rows (216 matched groups, 5 arms, n=1 per scenario), 8 cold, 8 restore, 16 intrusive phase. Each ZIP independently downloaded and original SHA-256 rehashed; 105 internal hash witnesses per OS independently rehashed. Expiry 2027-02-28. Executable hash is producer metadata (not binary archived).
- Linux artifact 15336322474, ZIP e5ab2cfb1fbfbc1f6f4e562b33e640d6dcacd02515c34d200d35d40beaf10be2, executable 9ad6b79999485437b3630cbae73b57d3888c01561b29f8a6b570507991e2d4d1.
- Windows artifact 15336287540, ZIP fc94b24e9535e7006825badf154b64f0cd7edee18d9c851ce9cc096c1665fd5c, executable 23db3225c2f545605c2e9770382cc11fc85f37e24e2b68dd37c8b8e594e99579.
- Sanitizer 15336407224, parity-transfer 15335734278 (original workflow reports PASS).
 
Selected raw matched ms, 2048² dense synthetic (75% initial occupancy), scattered dirty leaves; same Murmur wire:
| Dirty | OS | Old full | Packed full | Inc | Adaptive | Oracle-on |
|---|---|---:|---:|---:|---:|---:|
|1%|Linux|100.087|27.212|.412|.407|154.849|
|1%|Windows|54.193|16.277|.206|.220|76.943|
|100%|Linux|114.870|39.957|40.642|40.161|183.945|
|100%|Windows|67.286|28.789|29.243|29.948|109.818|

Across 216 matched groups median old/full ratio 4.035 Linux, 3.994 Windows. This is median of ratios across heterogeneous scenarios, not pooled throughput. Incremental slower than full in 14/216 Linux, 18/216 Windows, worst 1.192x/1.157x; at 8192 sparse 100% scattered Windows full 14.105ms, inc 15.150ms. All selected thresholds 1.01, thus adaptive degenerates to incremental for ordinary density. No useful crossover proven; retain explicit full fallback. Peak process RSS 174821376 Linux and 185761792 Windows bytes, maximum modeled retained capacity 79537784/68209016 bytes; cumulative high-water, not isolated arm cost. Oracle-on erases saving. No statistical precision from n=1. No claim of engine performance, historical timing equivalence or external independence.

Second campaign changes no wire or mixer: independent logical replay, source-shaped fixture roots, explicit full fallback at 100%, new seeds and three holdout repetitions; separate preregistration, not retrospective threshold fitting. Preserve initial negative and exact artifacts.
