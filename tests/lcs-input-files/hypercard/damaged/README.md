# Damaged HyperCard stacks

Input for `TestHyperCardImportDamagedStacks` in
`tests/lcs/core/interface/hypercard-import.livecodescript`. Each file is
one of the test stacks in the folder above, changed at random by a
mutation fuzzer (December 2026), and each one crashed the engine when it
was imported. They are kept as they were found, so that a change to the
importer is tried against the same damage. Like the stacks they were made
from, they are HyperCardPreview's test stacks (MIT, `../LICENSE.txt`).

| File | Made from | What crashed |
| --- | --- | --- |
| `BadTextStyleLength.stack` | `TestButtonProperties.stack` | a text record whose style length was 1: the run count wrapped and the runs were written past an empty array |
| `BitmapUnionTooWide.stack` | `TestV1.stack` | a picture whose mask and image rectangles were further apart than 16 bits hold: their union wrapped and the planes were copied past it |
| `BitmapTooBig.stack` | `TestBitmap.stack` | a picture of more than 4 GiB of pixels: the image could not be made and was drawn into anyway |
| `BitmapTooBigForMemory.stack` | `TestBitmap.stack` | a picture of 60,448 x 5,790 pixels, whose bitmap takes 1.4 GB: with too little memory left to compress it (the fuzzer gives an engine 2 GiB of address space; a 32-bit engine has not much more), the image was set to the compressed picture that was never made. It imports whole where there is memory enough, so its test limits an engine's memory |
| `ShortButtonContent.stack` | `TestStrangeFlags.stack` | a background button's contents record too short to hold any text |
