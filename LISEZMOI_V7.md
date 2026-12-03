# Oktoplus Synth V7 (version intermediaire)

## Compiler (comme pour les versions precedentes, via GitHub)
1. Extraire le zip. Sur le depot `atelier-grain` : Add file > Upload files.
2. Glisser **CMakeLists.txt**, le dossier **Source** (contient Plugin.cpp, Presets.h, Engines.h et le dossier `deferred`) et le dossier **Assets**. Commit changes.
3. Onglet Actions : attendre la coche verte, telecharger l'artefact `AtelierGrain-VST3-Windows`.
4. Copier le dossier `Oktoplus Synth.vst3` dans `C:\Program Files\Common Files\VST3` (Zrythm ou Ableton fermes), puis relancer l'analyse des plugins.
Le fichier `.github/workflows/build.yml` du depot reste inchange.

## Operationnel dans la V7 (integre dans le code)
- Anti-Peak : limiteur a anticipation (lookahead), plafond fixe -6 dBFS, detection inter-echantillons, lissage du gain, latence ajoutee a la latence declaree, interrupteur ON/OFF (nouvel identifiant `apOn`, actif par defaut).
- Analyseur de sortie : Peak, True Peak, LUFS Short-Term (3 s), LUFS Integrated (BS.1770, gating), reduction de gain, repere -9 LUFS (indicatif seulement, aucun gain automatique), bouton RESET.
- EQ : biquads a tableaux fixes (plus d'allocation dans le thread audio) ; en Low Cut 24 et High Cut 24 le Q est la resonance.
- ECHO Ping-Pong : l'entree n'alimente que la ligne gauche, les repetitions rebondissent gauche / droite.
- REVERB Mix : niveau sec compense (loi provisoire, non mesuree).
- Anti-click : rampe de 1,5 ms seulement pour les attaques inferieures a 3 ms.
- MAGIC : plus de numerotation, le Volume Master n'est jamais modifie, plus de diversite (OSC B, bruit, LFO), bouton UNDO.
- Presets : le Volume Master et Anti-Peak (parametres globaux) ne sont pas modifies par un changement de preset.
- Pile des notes legato sans allocation. Skins de boutons : plus aucun effet dessine par le code (fichiers inchanges).
- Identifiants : 103 historiques inchanges + 1 ajoute en fin de liste (`apOn`). 50 presets d'usine inchanges.

## Reporte (non integre, aucun code a moitie integre)
Interrupteurs de bypass par module, Pitch Env independant, bruit Green, mode Tape, Pump (Attack, ON/OFF, declenchement), REVERB (Time, modes, Shimmer, presets), ANALOG CIRCUIT, onglets SYNTH / ARP, arpegiateur et lanes de modulation (moteurs developpes et testes dans `Source/deferred/EnginesNext.h`, non compiles), flancs bois et aluminium, contours colores, LEDs, section Output verticale, format de preset versionne, presets Kick / Snare et ARP, skins a taille native.

## Non verifie
Compilation Windows (a faire via GitHub), chargement dans Zrythm et Ableton, ecoute, consommation CPU, loi de mixage de la reverb.
