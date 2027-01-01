# Pictures of a model

`studio-model FOLDER NAME` draws what `sculta-blood make` wrote in `FOLDER`, with the shadows and materials of [studio/render](../render/README.md).

```sh
studio-model build/pistol Pistolet                              four views in NAME-views.png
studio-model build/pistol Pistolet --view 28,-20 --size 1600x1066 -o big.png
studio-model build/chest Coffre --open -70                      turns the other objects around their pivot
```

It reads only these files, and needs no Roblox number. `bash tests/studio_models.sh` builds and draws all the models of `examples/models`.

`forge.patch` adds `studio model DIR NAME` to `studio/forge/main.blood` and builds this program in the `Makefile`; `git apply studio/model/forge.patch` puts it in place. It calls `sculta-blood`, built by `tools/build_sculta.py`, then this viewer.
