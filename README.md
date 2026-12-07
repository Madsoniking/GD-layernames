# Layer Names (GD 2.2091 / Geode 6.1)

Editor mod: give names to editor layers.

- The name of the current layer is shown under the layer number in the editor.
- A small **+** button opens the "Layer Names" window:
  - type a layer number and a name, press **Set** (empty name = delete the name);
  - **Go** jumps to the typed layer;
  - list of all named layers with **Go / Edit / trash** buttons, search by name or number, pages.
- Names are saved separately for every level.
- If the label or the + button overlap something, move them in the mod settings (offsets).

UNTESTED: written against the 2.2091 bindings and Geode 6.1 headers, but not compiled or run.

## How to build (free, ~10 min, no installs)
1. Create a NEW repo on github.com (name e.g. `GD-layernames`) and upload ALL files of this folder
   (including the hidden `.github` folder).
2. Open the repo's Actions tab, run "Build Geode Mod" (it also runs on every push).
3. When it finishes, download the "Build Output" artifact, unzip it:
   inside is `madsoniking.layer-names.geode`.
4. Put the .geode into `<GD folder>/geode/mods/`. Needs Geode 6.1.x.
5. If the build fails, send me the red error text from the Actions log and I'll fix the code.
