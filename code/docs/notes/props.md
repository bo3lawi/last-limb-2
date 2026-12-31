# props: hand-over
## Done
- weapon/ (29), shield/ (7), item/ (15), prop/ (52 meshes): all names of the brief exist, plus barrel, barrel_boom, dummy_*, weaponrack_full, bow_drawn. Kit: tools/assets/props_lib.py, props_parts.py.
- ui/: 16 textures, 2.38 MB with their lists. assets/out/ui/README.txt tells programmers borders, windows, positions; one .txt per atlas.
- Scripts: ui_lib (drawing kit), ui_icons, ui_frames, ui_cards, ui_buttons, ui_signs, ui_map (2D), ui_models, ui_logo (Blender), ui_check (four made-up screens from the .tex files). All: tools/assets/ui_all.sh.
## Must know
- gxtexconv (so ll.texture) forgets the alpha of CMPR: clear dots become opaque black. ui_lib.save('..', 'CMPR') uses its own encoder, as arena_kit.py does. Use RGB5A3 or one of these for anything with holes. ll.py is unchanged.
- ui_models, ui_logo need the pictures of props_tex.py in /tmp/shots/props/src (ui_all.sh makes them when missing) and the finished models.
- weapons atlas has cells of 168 x 84, not 128 x 64 as the brief said (reason in README.txt).
## Checked
- .tex files decoded again: clear dots of the CMPR pictures exactly right; nine patches, windows and lists used by ui_check.py. Sheets in /tmp/shots/props/ (ui_mock.png is the overview).
- A full run of ui_all.sh left the committed files unchanged. props_props2.py gives the same shapes, but coffin, gravestone1, gravestone3, pillar_broken and statue_knight in another order of corners each time: no need to commit those again. The other props_*.py were not run again.
## Not checked
- Nothing of ui/ has been drawn on GX or in Dolphin. Split screen sizes and text lengths are untested.
- Several models are over the triangle budget (tools list: statue_knight 1188, skullpile 1134, cart 1068, portcullis 1046, gate_frame 1010; weapons up to 684 against 400).
## Next, if there is time
- Lighter cart, portcullis, statue when an arena uses several. Spectators are about 170 to 200 triangles: use billboards for the far rows.
