# fuzz_text_product (dropped target)

`fuzz_text_product` fed bytes to `scwx::awips::TextProductFile::LoadData`. It is not a Mayhem
target because an upstream bug stops every Mayhem run of it from finishing:

- `TryParseSegmentHeader` (`wxdata/source/scwx/awips/text_product_message.cpp`, the multi-line
  UGC `while` loop) never ends when an ETX (`0x03`) byte follows a UGC line that has no
  expiration group. `util::getline` (`wxdata/source/scwx/util/streams.cpp`) un-reads the ETX
  and returns an empty line on every call. The loop makes no progress, and
  `ugcString_.push_back` grows memory until the process is killed.
- Mayhem runs 1 and 2 of `savantenvs/supercell-wx/fuzz-text-product` both ended `Run Failed`
  in behavior testing, after 168 s and 164 s.

`hang-ugc-etx.txt` is the smallest input from run 2 (100 bytes) that reaches the loop. The
harness here is the honest one: no input filter and no guard.
