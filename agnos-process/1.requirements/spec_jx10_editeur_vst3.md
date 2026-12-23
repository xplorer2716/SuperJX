# Éditeur / librairie VST3 pour Roland JX-10 (ROM Vecoven 3.x) — Spécification de haut niveau

Version 0.1, 23/12/2026. Entrée d'un projet AGNOS. Les points « à confirmer » ne sont pas des décisions.

## 1. Objectif
Éditer les Tones A (Upper) et B (Lower) simultanément, éditer les Patches et gérer une bibliothèque de sons. Projet open source.

## 2. Périmètre
- Cible : JX-10 avec ROM Vecoven 3.x (version exacte à confirmer).
- Hors périmètre V1 : ROM d'origine, ROM 4.x (paramètres différents), Kiwi-SJX, MKS-70, édition des fonctions Vecoven (arpégiateur, accords, C1/C2).
- Liaison : MIDI IN et OUT reliés à l'ordinateur.
- Livrables : plugin VST3 (Windows, macOS) et application autonome. Aucun DAW particulier visé.

## 3. Priorités
1. Éditeur A/B fiable.
2. Librairie et sauvegarde.

## 4. Exigences fonctionnelles

### 4.1 Édition des Tones (priorité 1)
- E1. Afficher A et B côte à côte, avec sections et enveloppes dessinées.
- E2. Modifier chaque Tone indépendamment.
- E3. Copier A vers B et B vers A.
- E4. Lier A+B : un réglage s'applique aux deux. À confirmer : valeur identique (proposé) ou décalage conservé.
- E5. Nommer les Tones.
- E6. Lire depuis le synthé l'état courant des deux Tones et du Patch (faisabilité à vérifier selon le firmware).

### 4.2 Édition des Patches (priorité 1)
- P1. Mode (Whole, Dual, Split), point de split, balance, portamento et autres paramètres de Patch.

### 4.3 Communication MIDI (priorité 1)
- M1. Transport d'édition configurable : **SysEx** ou **NRPN**.
- M2. Choix des ports et du canal MIDI.
- M3. Suivre en direct les réglages faits sur le synthé (dont le PG-800).
- M4. Temporiser les envois pour ne pas saturer le synthé.
- M5. Ne pas créer de boucle : une valeur reçue n'est pas réémise.
- M6. Indiquer quand une fonction est indisponible avec le transport choisi.

### 4.4 Intégration DAW (priorité 1)
- D1. Paramètres automatisables, distincts pour A et B.
- D2. Son complet enregistré dans le projet.
- D3. Au rechargement, envoyer le son du projet au synthé, sans écrire dans sa mémoire.

### 4.5 Librairie (priorité 2)
- L1. Gérer Tones et Patches séparément.
- L2. Classer et rechercher (nom, tags, favoris, banques).
- L3. Importer et exporter des fichiers `.syx`.
- L4. Importer des sons JX-8P (conversion du format).
- L5. Sauvegarder et restaurer toute la mémoire du synthé, avec confirmation avant écrasement.

## 5. Exigences non fonctionnelles
- N1. Aucune perte de son sans confirmation.
- N2. Fonctionne sans synthé connecté (édition et librairie).
- N3. Description des paramètres dans des données externes au code (préparer la 4.x).
- N4. Tests automatisés du codage MIDI avec des fichiers `.syx` réels, sans matériel.

## 6. Données protocole (à valider sur le matériel)
- Paramètre en SysEx : `F0 41 36 0c 24 ll 0g pp vv F7`. `ll` = 20 (Tone) ou 30 (Patch), `0g` = 01 ou 02.
- JX-8P : octet de format `21` au lieu de `24`.
- Le manuel 3.21 décrit aussi les dumps (APR, bulk `37H`).
- NRPN : des numéros distincts existent pour A, B et A+B (exemple cutoff : 23, 150, 278). Table complète : `SuperJX_NRPN.pdf`.
- Contradiction à lever : le panneau CTRLR `MKS-PG800` envoie son panneau « A » vers le groupe 02.

## 7. Risques à lever en premier
| Risque | Vérification |
|---|---|
| Certains DAW ou hôtes VST3 ne transmettent pas le SysEx | Prototype ; accès direct au port MIDI depuis le plugin |
| NRPN ne couvre pas tout (dumps, noms, Patch ; retour du synthé) | Lire la table NRPN, capturer le trafic |
| Port MIDI déjà pris par le DAW (notamment Windows) | Prototype sur les deux systèmes |
| Tampon MIDI du JX-10 saturé | Mesurer la temporisation minimale |
| Version de ROM (3.00 à 3.14 et plus) | Relever la version, lire les notes de version |

Conséquence : le suivi en direct (M3) et la sauvegarde (L5) peuvent nécessiter le SysEx, même si l'édition se fait en NRPN.

## 8. Choix techniques proposés (non décidés)
JUCE, C++. Vérifier la compatibilité des licences JUCE et VST3 avec la licence open source retenue.

## 9. Données à fournir au projet
- Manuel Vecoven 3.21 et `SuperJX_NRPN.pdf` : https://www.vecoven.com/superjx/downloads/files/
- Captures MIDI du JX-10 (PG-800, changement de Patch, bulk dump).
- Fichiers `.syx` : Tones, Patches, sauvegarde complète, sons JX-8P.
- Captures d'écran d'éditeurs existants (pour l'inspiration, sans copier leurs graphismes).
- Panneaux CTRLR `MKS-PG800` (vérifier les droits avant toute réutilisation).

## 10. Critères d'acceptation V1
- Chaque paramètre des Tones A et B modifié dans l'application change le son du bon Tone.
- Un projet DAW rechargé restitue le même son.
- Une sauvegarde complète puis restaurée redonne une mémoire identique (comparaison des dumps).

## 11. Questions ouvertes
- Version exacte de la ROM.
- Comportement du lien A+B (E4).
- Licence open source.
- Langue de l'interface.
