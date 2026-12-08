# Utiliser Clavion dans Ableton Live

Version anglaise et tableau des modes de sortie : [README, section « Using it in Live »](../../README.md#using-it-in-live).

## Pourquoi deux pistes

Live n'accepte pas les plugins d'effet MIDI tiers : un VST3 ou un AU ne peut être qu'un instrument ou un effet audio. Clavion est donc un **instrument** qui envoie du MIDI au lieu du son. Si on le glisse sur une piste qui a déjà un instrument, Live remplace cet instrument. Le son passe par une seconde piste qui écoute la piste Clavion (« MIDI From »).

## Installation (une fois)

1. Compiler (voir le README) ou copier le VST3 / l'AU dans `~/Library/Audio/Plug-Ins/`.
2. Live > Réglages > Plug-ins : activer « Use VST3 Plug-In System Folders » et « Use Audio Units v2 », puis **Rescan**. Clavion apparaît dans le navigateur sous Plug-ins > Temper Lab.

## Routage pas à pas

1. **Prendre la version VST3.** Live ne récupère pas le MIDI qui sort d'un plugin Audio Units, seulement d'un VST2/VST3. Dans le navigateur, prendre Clavion dans **Plug-ins > VST3**, pas dans Audio Units. Avec la version AU, le second menu de « MIDI From » ne propose que « Pre FX » et « Post FX », les notes n'arrivent jamais sur la piste son, et Clavion affiche un avertissement rouge en haut de la grille.
2. **Piste Clavion** : créer une piste MIDI vide (Cmd+Maj+T) et y glisser Clavion. Le déposer sur une piste vide ou dans l'espace vide sous les pistes, jamais sur une piste qui contient déjà un instrument. Cette piste ne produit aucun son.
3. **Piste son** : sur une autre piste MIDI, charger l'instrument à jouer (Drum Rack, Simpler, Drift, Wavetable, synthé tiers…).
4. **Afficher la section In/Out** si les menus de routage sont masqués : menu View > In/Out, ou **Cmd+Option+I**. En vue Session, les menus apparaissent sous les slots de clips de chaque piste ; le petit bouton **I/O** en bas à droite du mixeur les affiche aussi. En vue Arrangement, ils apparaissent à droite des noms de pistes.
5. **Sur la piste son** (pas sur la piste Clavion) :
   - **MIDI From**, premier menu : la piste Clavion (par exemple « 1-MIDI ») ;
   - **MIDI From**, second menu juste en dessous : **Clavion** (pas « Pre FX » ni « Post FX ») ; si « Clavion » n'apparaît pas, la piste contient la version AU : voir l'étape 1 ;
   - **Monitor** : **In**. Avec « Auto », la piste n'écoute que lorsqu'elle est armée.
6. Lancer la lecture de Live : Clavion joue son pattern en boucle, calé sur le tempo et les mesures de Live, et la piste son le joue.

Astuces :
- Sélectionner les deux pistes puis Cmd+G : elles sont groupées et se replient en une seule ligne.
- Plusieurs pistes son peuvent écouter la même piste Clavion (superposition de sons).
- Un clic sur le clavier de gauche de Clavion, ou le clavier de saisie, envoie aussi la note : pratique pour vérifier le routage sans lancer la lecture.
- Pour obtenir un clip Live : glisser le bouton **Drag MIDI** sur un slot de clip, ou armer la piste son et enregistrer.

## Ce que chaque mode de sortie envoie (bouton « Out »)

- **Plain** (par défaut) : notes, vélocité, vélocité de relâchement. Le pan, Mod X/Y, le fine pitch, les slides et le porta ne sont **pas envoyés**.
- **Mono bend** : en plus, slides, porta et fine pitch en pitch bend de canal. Pour Simpler/Sampler avec un one-shot ou un synthé sans MPE. Régler la même plage de pitch bend dans Clavion et dans l'instrument.
- **MPE** : un canal par note, pitch bend par note, CC74 (Mod X), pression (Mod Y), CC10 (pan). Pour Wavetable, Drift, Meld, Sampler en MPE et les synthés MPE tiers.

**Pan par note** : envoyé seulement en MPE, en CC10 sur le canal de chaque note, et seuls les instruments qui associent le CC10 au panoramique le suivent. Les instruments de Live et les Drum Racks n'utilisent pas le CC10 : avec eux, la lane Panning n'a pas d'effet audible (dans un Drum Rack, le pan se règle par pad). Dans FL Studio le pan par note marche parce que les plugins de FL le lisent directement ; Live n'a pas d'équivalent.
