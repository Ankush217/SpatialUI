# Third-party notices

SpatialUI's own source is distributed under [Apache License 2.0](LICENSE).
The following bundled fonts are not covered by that license:

- Inter: `Inter.ttf`, distributed under the SIL Open Font License 1.1.
  See [the Inter copyright and license](Inter-LICENSE.txt).
- Noto Sans Arabic, Bengali, and Hebrew: the `.ttf` assets in `fonts/`,
  distributed under the SIL Open Font License 1.1.
  See [the Noto copyright and license](fonts/NOTO-LICENSE.txt).

Keep the applicable font notices with those files when redistributing them.
System libraries and build tools are obtained separately under their own terms.

## Bundled asset importers

- [cgltf](https://github.com/jkuhlmann/cgltf) v1.15,
  commit `360db1a95480fe102ae9c69b27c5d101167ff5ba`:
  [MIT license](third_party/cgltf/LICENSE).
- [ufbx](https://github.com/ufbx/ufbx) v0.9.0,
  commit `ed72105839935fb3093405213b3225d1d1386930`:
  [dual-license notice](third_party/ufbx/LICENSE). SpatialUI uses the MIT option.

These files are vendored as upstream source, not downloaded during the build.
