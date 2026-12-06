# Oktoplus Synth V7.2 (V7 + skin "Starship" + melange equal-power reverb / echo)

## Compiler (via GitHub)
1. Extraire le zip. Sur le depot `atelier-grain` : Add file > Upload files, puis glisser **CMakeLists.txt**, le dossier **Source** et le dossier **Assets**. Commit changes.
2. Onglet Actions : attendre la coche verte, telecharger l'artefact `AtelierGrain-VST3-Windows`.
3. Fermer Ableton. SUPPRIMER toutes les anciennes copies de `Oktoplus Synth.vst3` (dossier `C:\Program Files\Common Files\VST3` et tout dossier VST3 personnalise declare dans Ableton), puis copier le nouveau dossier.
4. Rouvrir Ableton et relancer l'analyse des plugins.

## Verifier que c'est bien la nouvelle version
En bas a gauche de la fenetre du plugin, une petite etiquette grise indique **V7.2 STARSHIP**. Si elle n'apparait pas, Ableton charge encore une ancienne copie du plugin.

## Contenu
- Skin Starship : fond blanc casse / gris clair, modules gris tres fonce a coins arrondis avec pastille et onglet orange, bandes orange en haut et en bas, plaque d'identification "OKTOPLUS" en bas, logo officiel sur plaque sombre, ecrans a liseré orange, courbes OSC / FILTER / AMP ENV / EQ en orange `0xffff8a2a`, lampes en verre clair avec filament orange.
- Melange reverb et echo : crossfade a puissance constante (cos / sin), demande explicite.
- Inchange : knobs (images d'origine), faders, identifiants de parametres, presets, Anti-Peak, analyseur, EQ, MAGIC / UNDO.
- Plus aucune texture (chassis.jpg et bois supprimes du projet).

## Non verifie
Rendu reel a l'ecran, compilation Windows (GitHub), ecoute (niveaux de reverb et d'echo changes), CPU.
