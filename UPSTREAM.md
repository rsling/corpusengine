# Upstream sources

NoSketch Engine publishes no version-control repository; release tarballs are
the only source. They were downloaded on 2026-12-09 from

- https://corpora.fi.muni.cz/noske/current/src/
- https://corpora.fi.muni.cz/noske/archive/src/
- https://corpora.fi.muni.cz/noske/src/ (including the `archive/` subdirectories)

and imported by `tools/import_upstream.py` onto the `upstream` branch, one
commit and one tag `upstream/<name>-<version>` per tarball. Each tagged tree
was compared with a fresh extraction of its tarball and is identical, apart
from empty directories, which git does not store.

Commit dates are the newest file date inside each tarball, not the dates of
upstream's directory listings.

## Importing a new upstream release

    git switch upstream
    # put the new tarball into _upstream/tarballs/
    python3 -I tools/import_upstream.py _upstream/tarballs

Add its checksum to the table below.

`upstream` is not merged into `main`. This fork has major changes, removals
and additions, so each new release is analysed, for example with
`git diff upstream/<name>-<old> upstream/<name>-<new>`, and what `main`
needs is taken over selectively.

## Not imported

- `manatee-bundle-open-*`: aggregates of manatee and finlib that duplicate the
  separate tarballs of the same version.

`finlib` was a separate library until manatee-open 2.158.8 (2018), which ships
it as `manatee/finlib/`. The standalone `finlib/` directory is removed in that
commit.

## Checksums

Upstream publishes neither checksums nor signatures, so these only record what
was downloaded; they do not authenticate it.

| SHA-256 | Tarball |
|---|---|
| `e71fb39c193fa5a438b3cb4b7d1fd4f1ee6a47e7c2c65e0932dc3681dd81f118` | bonito2-open-2.62.3.tar.gz |
| `b0ed2f2ff30a8611ced442c076d0a5b453204052752fb158f510f77804b56b1d` | bonito2-open-2.64.4.tar.gz |
| `10d6ec4c9df894ca7f47b9eb5ea7fbe73697e69016de58b146cb1f3eb81828bf` | bonito2-open-2.64.5.tar.gz |
| `aaea200141e42a86acba1e2af3ce1b94d67475df4d5a7b6e0ad12a26b08d4fdd` | bonito2-open-2.68.tar.gz |
| `1ce4bbea4c496bbab5f8b7761782dcca810035f5671576524e9d5c96e1866bcd` | bonito2-open-2.91.13.tar.gz |
| `12bc699c1e47ed964d62f5cb28a5ca9c6791b27da5503bb60115d3a939ba5d10` | bonito-open-3.38.8.tar.gz |
| `a47a4b416de055889e6a48153fb8199d1ab4fcf827dc02d372a2beae62ebfc22` | bonito-open-3.45.10.tar.gz |
| `f2b770b282654a4f181e330a6e2ecc4532b557b471324cecacb47abf0cf8f0ae` | bonito-open-3.45.11.tar.gz |
| `6ae56ab97892819a224c3f60450707f95f394c5d13a8c44b86aae020f0b0873a` | bonito-open-3.45.12.tar.gz |
| `3ac063f8e8ad61e52ea66c82f39f9b77efa92606eb65cdb9758a84a883937f3b` | bonito-open-3.45.13.tar.gz |
| `e77dd31772c7c9d4e7c853e4fede8bfff92680600bd1fa0ef2f82abb317712b1` | bonito-open-3.48.9.tar.gz |
| `00ca8276a239a4e1e693271d1c94d8514f25b0978a09023f51a7c22625484ccd` | bonito-open-3.56.8.tar.gz |
| `201e1c40af20b2ee496ee6ec985b2631a8da3c34caec9ee7e3aae20888e6525b` | bonito-open-3.79.tar.gz |
| `103c47bd951dde7fd67920089f936f991afca04298415eec0f93aa75bf409c0f` | bonito-open-3.80.5.tar.gz |
| `0329e37740c44dcf05b30b8309404672de1176dc8da8b8e3410dac9ed148dade` | bonito-open-3.86.10.tar.gz |
| `6a87f800459155333c3d048987fc3e15f2d40a7a5e9526987c7d956f8be2f40e` | bonito-open-3.88.9.tar.gz |
| `5622f4408a5a8b378e785211334cb96462e4a4d6a7707f31a885cf87c49b3cbd` | bonito-open-3.97.5.tar.gz |
| `33ef6368afb89cfe625e8b5d7fcfe9dab2349a403564e52d9bcbbb5143876d20` | bonito-open-3.97.6.tar.gz |
| `94020a7080d6a800d8002320933eb90b38e050e010b4635a4e7ce819904a5800` | bonito-open-3.99.9.tar.gz |
| `af370297d81f6bd75f31468ede22f05a050eeba4ab3a1885c790bba8cfa2ac46` | bonito-open-3.105.1.tar.gz |
| `4d699ce37aef5d8c7454282fba407115755ac7746d8f7425bf777b74feaa9d6b` | bonito-open-3.116.13.tar.gz |
| `31ef06634158ff63b1cb80cb59845e92991f46150a78ad726b89e5a5e9c9b20a` | bonito-open-4.24.6.tar.gz |
| `c0dc859b0e50db4a1aaa9de58fccbe42710d3b34f88d8303be0c5db7e338cbe7` | bonito-open-5.55.5.tar.gz |
| `82ac5d60e2cf02bbb345132fbf71caee98f8fda6ddc37a1177d60790d397e811` | bonito-open-5.57.6.tar.gz |
| `c9fa4b283a45f2eb45fac1f94989fdabe898a687dcf0fce33469db6aecf45a5b` | bonito-open-5.58.1.tar.gz |
| `c92a8d649dd8a3b6d8b178e821f735547a4237889a7d994f0ae417ed806f6f05` | bonito-open-5.63.9.tar.gz |
| `91c81b0ad113e07a0f879dd5dc8b4fbe1293b1cc7bbaf6c7500598e7ba9e2bdb` | bonito-open-5.66.3.tar.gz |
| `6e83d6ad10402e706eee51f3fe9334336daa25101178ca51997d484ce31cb358` | bonito-open-5.71.9.tar.gz |
| `0b5b66fc804f05119c037c3814487e8135927c60a21c80e8fa05d4b17ec46264` | bonito-open-5.71.14.tar.gz |
| `6ab9201a41d98ba30127f7d548733a56240ea42efa29901bad9198ec9c942f47` | bonito-open-5.71.15.tar.gz |
| `f55b1ed21ed9dc958a520062f2c6f11aa7f19d63e09acff9c0f82112afd70516` | bonito-open-5.87.9.tar.gz |
| `1cf16802a4679d6ac0417aef3508c649b7710d38ac0cc06ecbbfcb622e2eb0ac` | crystal-open-2.14.tar.gz |
| `082f4f9299c1b963eaa3eab186b24b8fc175e68a6985711a23aa7e343c755ba3` | crystal-open-2.107.tar.gz |
| `6b2f07d3a6aa1d09c745c86e53b5181e9730611f4df73dcf34b41e2991e4feb5` | crystal-open-2.114.tar.gz |
| `be85b2e42d8a04ac676f188b518d22c04702e235ad9537e5ebf3d87c39c2bc48` | crystal-open-2.121.3.tar.gz |
| `a65f0d475a6e0e4f7c7784c8aecbc2590bedb96181f34898f4384c00172a0e22` | crystal-open-2.124.tar.gz |
| `9fb25b3a397f0a3a708091e054ee7531bcfb1e6faedf25e3f15fc3edc61bfd7a` | crystal-open-2.129.1.tar.gz |
| `7eee5a1ca5441a8808a030ce17576ed95d4dab7437f27683fda3363a932b9bf9` | crystal-open-2.130.1.tar.gz |
| `cb1c8d1069a8385d35bc5b4dd855c996971d3a71ce53d63d95b14aa717cd04d0` | crystal-open-2.142.tar.gz |
| `0a9807ce537b1bdaf5d46845b5d6f4fa8ab0beda0f1866c1fae4ba625e8ef9b8` | crystal-open-2.165.2.tar.gz |
| `ba48aee01d730a0f928e7293cb1791c1a92629217bdee764c4498da77d1654c4` | crystal-open-2.166.3.tar.gz |
| `3d0fa1a9aab4a5ac8c06fa576abfd85366ccf76450e8b0dbefc342fb37163b12` | crystal-open-2.166.4.tar.gz |
| `51f3b01d070086db7e26fea55ef38df24bec7959feda26a8f4647dc5449b6aa5` | crystal-open-2.178.2.tar.gz |
| `519e9ef6fe974f97a80d653c40bc6080ba8806d76f1c27b12c6f27afe2164457` | crystal-open-3.0.4.tar.gz |
| `259b31c785ab008b3896ac6859b9c7d0e3edbe678a3d2f315c5c5f09b210b117` | finlib-2.11.tar.gz |
| `a6f69a5bb9ef677d53d27d84bc5c758672291dc4b16d10d074eb3b0a6f3c635d` | finlib-2.19.3.tar.gz |
| `59e93742c8ede2cc581737b29f3db64653347733de567836cf8be3dc31b3d8e0` | finlib-2.28.2.tar.gz |
| `1c57989e0fffd84dd74804ce5e79a769b24bb072d74e6e0829705e5ba66e2708` | finlib-2.31.tar.gz |
| `cef86fe29b6ce89dd68ad977ac1709ca605d3950fe16e5806533bd486b64ff81` | finlib-2.33.tar.gz |
| `c34f96beb527e0a45ff1a6679f2fecc1c21058e80d4704996f6ee8b25f393806` | finlib-2.33.1.tar.gz |
| `3283de7dbe5a5170da4323b59cd1e59270af86c7820e8bb989d25e5d8f7b0427` | finlib-2.35.1.tar.gz |
| `a227c570bb5f576bdc9b09ce79d6cf46c1148e5a8bd0a208de9c63c2c4f01118` | finlib-2.35.2.tar.gz |
| `5a7914633676eb348b9ca6bf09dc0c78a5b8b4a97d280263f14f8c8140934452` | finlib-2.36.5.tar.gz |
| `0ff4a2f0fecf2dd521e09dd94aca6c21943101a3dc786d76b38bbadf1d2b74bf` | gdex-3.12.tar.gz |
| `ab6dd1985bc38458985484bec5c7c0d78a52653320420ef4ce091203239994a2` | gdex-4.12.tar.gz |
| `4254a6a0e4faacca6594e1b2a161fdb012bf7840ffdc6dc0c7c99ffabed80381` | gdex-4.13.2.tar.gz |
| `5a9d26f63def46f558801a3a8baf0bac00dd31a7c5beb43b190e51312014e300` | gdex-4.13.13.tar.gz |
| `d422db1303460eb02330b4cb49abe66cdbcaf954569b8dd5fc75f0aae330ed4f` | manatee-bundle-open-2.33.1.tar.gz |
| `79486c2a4374cf8b3418f25ddbeea29712992fa658a2c991b00d3db435709cc5` | manatee-bundle-open-2.59.1.tar.gz |
| `9ac872a292cbcf0510707876be3f3e6db27b1106a60aac10bf65dc79cd622625` | manatee-bundle-open-2.59.2.tar.gz |
| `e4572abc5696eb23e4189193fa97241217939ffbbfd911af27d0f2a91447fa85` | manatee-open-2.33.1.tar.gz |
| `b8527bea717b6e59b1c5021ce4b18f896584fc2453aca335aeab77f12754c56a` | manatee-open-2.33.2.tar.gz |
| `32b9338831ffabc2c579fb4f0773de5ee7001fad2c4c2276f4bfbb466e5e20ef` | manatee-open-2.59.1.tar.gz |
| `d539fa06373d203e1c8d66a6511ad904f19de4d08120c237ea2bb0038d307fe5` | manatee-open-2.59.2.tar.gz |
| `09e26cc7e21e73b3a1d264684e95a4362cfa6621136ade0e70691b8774f6f28d` | manatee-open-2.107.1.tar.gz |
| `c428cdad5e40f5e2c8a2ea779b1e80aadbc4d818f71fa2de43e1f5eb6db712d9` | manatee-open-2.121.1.tar.gz |
| `5900678bf04f63a3c61f8ef7a2af53dd0458ca425fe894669e496ab370a07a03` | manatee-open-2.129.2.tar.gz |
| `b4da740c25e329793ec08dbcfe65acb22f258bb7f9b13bcdde3ba72f07e8169f` | manatee-open-2.130.6.tar.gz |
| `b747ae11779df25fbf0c6e7ca231ce9617d7c7711b28d0f3a966e06d86758d00` | manatee-open-2.137.2.tar.gz |
| `23b3f116fd3cbe742a42d545a31a76d2bf4a7dd334b341024c276ac4a77d3e45` | manatee-open-2.139.3.tar.gz |
| `7f4be5df08601c4c75e5dec55fdd6092000112431317e07c9a83c405b8675739` | manatee-open-2.150.tar.gz |
| `b7f799574217e6e1c0976105a63e02b03e043836952d1f88fc66961483abb1e0` | manatee-open-2.151.5.tar.gz |
| `cdba7445f611fb0136535680bfa39e0549b2d4950dcd79f8bc26598893eaa8a5` | manatee-open-2.158.8.tar.gz |
| `c7d09acf0fc4fc5883cf1f2722fe2ee79cb7ad6ba3a2c0d5a6f0b2d5370272e1` | manatee-open-2.167.8.tar.gz |
| `8fbef0803755bde25b8a4cbf32d36d72590d0baaacf920cd1a67d83b0597fee1` | manatee-open-2.167.10.tar.gz |
| `f051f7fcd87ac5d6ce05e6df2fd5b6a1e37d20c3f41d6712e56bea3fe53d7b01` | manatee-open-2.207.2.tar.gz |
| `c067f8ad0b15e6a20dc6c391e7d510b98a8962dfd479672be9e569a76021ff36` | manatee-open-2.208.tar.gz |
| `7108985516d653401aa597564a5e5f8d96ed05df65cf830ae23d97e3462d7cc0` | manatee-open-2.214.1.tar.gz |
| `18a767ee19b67dae9de05777195326d93907c4ff94cd7e98cd002c262885a648` | manatee-open-2.223.6.tar.gz |
| `713bcebd4333d742b827ab3ef9ecfd745bf8803164a07009dd57726be56de265` | manatee-open-2.225.8.tar.gz |
| `a32daa1a320be7d4a628f4c2bec7a6a23d864d3cee183de7ca899f42eb3e788a` | manatee-open-2.238.7.tar.gz |
| `6b039b994e75105b40aab47f0afbdb3480f72e701192ddef4eb00137f15674f4` | susanne-example-source.tar.bz2 |
