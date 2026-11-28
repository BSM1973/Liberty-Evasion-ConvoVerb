# EVASION CONVOVERB — Manuel utilisateur (v0.9.2)
Liberty Music Software — Beyond Space. Beyond Reality.

## Installation
macOS Apple Silicon : installer le PKG signé et notarisé lorsqu'il est disponible. Les formats AU et VST3 sont installés dans /Library/Audio/Plug-Ins/Components et /Library/Audio/Plug-Ins/VST3. Windows 64 bits : fermer le DAW, exécuter l'installateur EXE et rescanner les VST3 (dossier standard Common Files/VST3). L'EXE n'est pas signé Authenticode. Le plugin est un effet, pas un instrument. Le format Standalone n'est pas fourni. Dans le DAW, insérer Evasion ConvoVerb sur une piste ou un retour auxiliaire (Mix 100 % pour ce dernier).

## Prise en main
Choisir un espace Factory ou un preset parmi 100. Les 70 IR originales sont générées de façon procédurale, non mesurées dans des lieux réels. Sélectionner A ou B pour éditer son moteur. PRE-DELAY retarde l'effet, DECAY façonne l'enveloppe de l'IR, SIZE modifie sa durée, DAMPING atténue les aigus, WIDTH règle la largeur et MIX équilibre direct/réverbéré. MORPH A/B mélange les moteurs. La latence déclarée est de 256 échantillons.

## Réponses impulsionnelles
Importer WAV/AIFF ou glisser un fichier sur le plugin. Mono, stéréo ou quatre canaux LL, LR, RL, RR (entrée vers sortie). Les fichiers sources sont limités à 8 secondes, les IR éditées à 4 secondes. SOURCE/EDITED alterne les vues ; déplacer les marqueurs en mode SOURCE. IR EDIT : début/fin, fondus, balance early/late, inversion, normalisation. L'export produit un WAV 24 bits à quatre canaux ; choisir un nouveau nom et normaliser si nécessaire. Les IR personnelles restent liées par chemin : conserver les fichiers originaux et les relier en cas de déplacement. La préécoute nécessite un moteur audio actif.

## TONE et DYNAMICS
Égalisation indépendante A/B : low shelf, bell fréquence/gain/Q, high shelf, damping shelf. EQ GRAPH permet de déplacer les bandes ; Q reste dans TONE. Le Low Cut global filtre le signal humide. Ducking : profondeur, seuil, ratio, attaque, relâchement ; activer le bus sidechain dans le DAW pour utiliser une source externe. Sans bus actif, le détecteur interne est utilisé. Gate : seuil, attaque, maintien, relâchement ; détecteur interne.

## DUAL ENGINE
Parallel : convolution A et B en parallèle. Serial : B traite A ; le morphing mélange A et B(A). Stereo Split : canaux gauche/droit. Mid/Side : centre/côtés. Frequency Split : bandes basse/haute complémentaires, fréquence réglable. Les modes split ont des poids unitaires au centre du morphing. Solo, Mute, polarité, gain, panoramique, largeur. Phase-aware morph compense certaines variations de niveau, pas toutes les annulations. Les changements de routage ne conservent pas intégralement les anciennes queues.

## CREATIVE
SPACE : Freeze conserve l'énergie du réseau algorithmique FDN (pas une copie exacte de la queue convolution), Hybrid Mix, decay/damping algorithmique, Shimmer (-24 à +24 demi-tons), feedback, Reverse par fenêtres avec courbure et durée. MOTION : profondeur, vitesse, phase stéréo, sinus/triangle/dent de scie/carré, synchronisation tempo et divisions normales/pointées/triolets A/B. Pré-delay synchronisé limité à 4 s ; sans tempo hôte, 120 BPM. ENVELOPE : montant positif ouvre la réverbération avec le niveau, négatif la réduit ; seuil, attaque, relâchement. Les réglages créatifs sont neutres par défaut.

## ANALYZER et presets
FFT stéréo 4096 échantillons, goniomètre, corrélation. Les dessins de propagation sont artistiques. Navigateur : recherche, catégories, favoris, export/import .evpreset. Les presets sauvegardent paramètres et chemins des IR ; les fichiers ne sont pas incorporés. Clic droit sur un paramètre : MIDI Learn, puis déplacer un CC ; supprimer l'affectation ou réinitialiser depuis le menu. Les paramètres sont automatisables, les transformations d'IR sont asynchrones (pas sample-accurate). Sauvegarder le projet et exporter un preset pour transférer les réglages.

## Réglages et assistance
Mode Reduced animation pour limiter le rafraîchissement, Lighter space view pour éclaircir la vue. Si le son est absent : vérifier Mix, bypass, mute, gain, bus, fichier IR et état de chargement. Les longues IR denses, les transitions et les très petits buffers peuvent augmenter la charge CPU. Réduire la durée IR ou augmenter le buffer en cas de craquements. Ce manuel décrit la v0.9.2 ; la validation finale dans les DAW et les installateurs est distincte. Assistance : https://libertymusicsoftware.com/

## Langue de l'interface
Le sélecteur Français / English se trouve dans la barre supérieure. Le français est la langue initiale ; le choix est enregistré localement pour les prochaines instances. Les noms des presets et les identifiants d'automation restent inchangés. Le bouton SOURCE / ÉDITÉE est placé sous la forme d'onde ; les poignées élargies sont accessibles aux deux extrémités.
