# Backlog Nicolas — Week-end 26-27 avril 2026

## 1. Contexte

**Objectif principal : la main droite doit rouler dans le labyrinthe reel le mercredi 29 avril pour la demonstration.**

**Objectif secondaire (si le reste tourne) : commencer le portage DFS + Dijkstra en C++ pour la competition du 4 mai.**

Le rapport final se rend le **29 avril 23h59**. Ce que tu livres avant le **lundi 27 matin** sera integre au Chapter V.C :
- Si la main droite tourne le dimanche soir -> rapport ecrit "validated on target hardware"
- Sinon -> rapport ecrit "designed and integrated, final validation during improvement week"

Regle pragmatique : **que ca compile et que ca tourne. On ameliore ensuite.**

---

## 2. Architecture du code

3 couches, chaque couche ne parle qu'a celle du dessous.

| Couche | Fichier(s) | Responsabilite |
|---|---|---|
| 3 — Navigation | `right_hand.h` / `right_hand.cpp` | Decision (ou aller) |
| 2 — Mouvements | `mouvements.h` / `mouvements.cpp` | Primitives (avancer case, tourner 90°, centrer) |
| 1 — Hardware | `hardware.h` / `hardware.cpp` | Capteurs, moteurs, I2C, encodeurs, boutons, LEDs |
| Config | `config.h` | Tous les pins, adresses I2C, seuils, vitesses |
| Main | `robot_main.ino` | `setup()`, `loop()`, master flowchart (etats + boutons) |

**Regle absolue** : ne jamais appeler `analogWrite`, `pulseIn`, `Wire.xxx`, `pcfX.digitalWrite` ailleurs que dans `hardware.cpp`. Si tu as besoin d'une nouvelle fonction bas niveau, tu l'ajoutes dans `hardware.h` / `hardware.cpp` et les autres couches l'appellent.

---

## 3. HMI — Interface utilisateur

### 3.1 Boutons poussoirs (cables sur PCF8574 U19)

| Bouton | Pin PCF | Role |
|---|---|---|
| S2 | P4 | Lance l'algorithme **Right-hand** |
| S3 | P5 | Lance l'algorithme **DFS** (non implemente ce we) |
| S4 | P6 | Lance l'algorithme **Dijkstra** (non implemente ce we) |

Les boutons sont en **pull-down actif** : au repos ils lisent `LOW`, quand presses ils lisent `HIGH`. Anti-rebond gere par `hw_wait_any_button()` dans `hardware.cpp`.

### 3.2 LEDs de statut (cablees sur PCF8574 U25)

| LED | Pin PCF | Allumee quand |
|---|---|---|
| LE1 | P3 | Robot alimente et pret (en attente d'un appui bouton) |
| LE2 | P4 | Right-hand en cours d'execution |
| LE3 | P5 | DFS en cours d'execution |
| LE4 | P6 | Dijkstra en cours d'execution |
| LE5 | P7 | Ligne d'arrivee detectee (fin de course reussie) |

### 3.3 Sequence d'utilisation nominale

1. Switch S1 ON -> alim, ESP8266 demarre
2. `setup()` s'execute, **LE1 s'allume** (robot pret)
3. L'utilisateur presse **S2** pour lancer le right-hand
4. **LE2 s'allume**, le robot commence a rouler
5. Le robot traverse le labyrinthe en suivant le mur de droite
6. Quand le capteur IR detecte la bande rouge : **LE2 s'eteint, LE5 s'allume**, moteurs stop, fin
7. Pour relancer : couper S1, re-alimenter

---

## 4. Setup environnement (samedi matin, ~1h)

### 4.1 Installer Git

Telecharge : https://git-scm.com/download/win

Installation : **Next** partout, SAUF sur l'ecran **"Choosing the default editor"** ou tu selectionnes **"Use Visual Studio Code as Git's default editor"**.

### 4.2 Installer VS Code

Telecharge : https://code.visualstudio.com/

Install standard, Next partout.

### 4.3 Extensions VS Code

Dans VS Code, icone **Extensions** (4 carres a gauche de la fenetre). Cherche et installe :

- **Arduino** par **moozzyk**
- **C/C++** par **Microsoft**
- **GitHub Pull Requests** par **GitHub**

### 4.4 Cloner le repo

Ouvre un terminal PowerShell Windows (clic droit sur le bureau -> Ouvrir dans le terminal). Place-toi dans ton dossier Documents :

```
cd Documents
git clone https://github.com/titouanlipovac/Icam-mazerobot.git
cd Icam-mazerobot
```

Quand GitHub demande de s'authentifier, fais-le via le navigateur (popup automatique).

Ensuite dans VS Code : **File -> Open Folder -> Icam-mazerobot**. Accepte "Yes, I trust the authors".

### 4.5 Installer Arduino IDE + bibliotheques ESP8266

1. Telecharge Arduino IDE 2.x : https://www.arduino.cc/en/software
2. Ouvre Arduino IDE -> **File -> Preferences -> Additional Boards Manager URLs**, colle :
   ```
   https://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
3. **Tools -> Board -> Boards Manager** -> cherche `esp8266` -> installe **esp8266 by ESP8266 Community**
4. **Tools -> Manage Libraries** -> cherche et installe **"PCF8574 library" par Rob Tillaart**
5. **Tools -> Board -> ESP8266 Boards -> NodeMCU 1.0 (ESP-12E Module)**

### 4.6 Test compilation

1. Arduino IDE -> **File -> Open** -> `Icam-mazerobot/code/robot_main/robot_main.ino`
2. Clique **Verify** (coche en haut a gauche)
3. Si ca compile sans erreur -> environnement OK
4. Si erreur sur `PCF8574.h` -> verifie que la lib est installee et que le board est bien NodeMCU 1.0
5. Autre erreur -> WhatsApp groupe avec message d'erreur complet

---

## 5. Comprendre le code existant (30 min)

Ouvre les fichiers **dans cet ordre** :

1. `config.h` — tous les pins et parametres, source de verite
2. `hardware.h` puis `hardware.cpp` — couche materielle (I2C, HC-SR04, encodeurs, moteurs, boutons, LEDs)
3. `mouvements.h` puis `mouvements.cpp` — primitives (avancer_case, tourner_90, centrer)
4. `right_hand.h` puis `right_hand.cpp` — algo de decision
5. `robot_main.ino` — machine a etats + gestion boutons/LEDs

**Tu as une question sur le code ?** WhatsApp groupe, n'attends pas.

---

## 6. Avertissement important — Switches RX/TX

Les encodeurs sont cables sur **RX (GPIO3) et TX (GPIO1)**, avec des **switches physiques** pour pouvoir flasher le code.

**Procedure obligatoire a chaque flashage** :
1. **Switches OFF** (deconnectent les encodeurs)
2. Upload du code via Arduino IDE
3. Une fois upload termine, **Switches ON** (reconnectent les encodeurs)

**Consequence** : tant que les switches sont ON, **Serial.print ne marchera pas** (GPIO1/3 sont occupees par les encodeurs). Donc pour debugger un test qui utilise les encodeurs, tu n'auras pas de Serial Monitor. Solutions possibles :
- Tester d'abord sans encodeurs (switches OFF), avec Serial.print a fond
- Puis tester avec encodeurs (switches ON), en regardant le comportement physique du robot et les LEDs

---

## 7. Verification initiale (samedi, 30 min)

Avant de toucher a quoi que ce soit :

### 7.1 Scanner I2C

Arduino IDE -> **File -> Examples -> Wire -> i2c_scanner**. Upload sur l'ESP8266 (switches RX/TX OFF), ouvre Serial Monitor (115200 bauds). Tu dois voir apparaitre :

- `0x24` (PCF8574 U19 : moteurs + IR + boutons)
- `0x25` (PCF8574 U25 : TRIG ultrasons + LEDs)
- `0x68` (MPU-6050)

Si une adresse manque -> cablage I2C a reverifier avec Evan.

### 7.2 Mesure de l'entraxe

Dans `config.h`, la constante `ENTRAXE_MM` est estimee a **110 mm**. C'est probablement inexact. Mesure precisement au pied a coulisse sur le robot reel et ajuste `ENTRAXE_MM`. Recalcule ensuite `TICKS_PAR_90` :

```
TICKS_PAR_90 = (pi × ENTRAXE_MM / 4) / 0.259
```

Exemple : ENTRAXE_MM = 115 -> TICKS_PAR_90 = (pi × 115 / 4) / 0.259 ≈ 349

---

## 8. Tests unitaires progressifs (samedi matin/apres-midi, 3-4h)

On construit la confiance etage par etage. **Ne passe pas a l'etape suivante tant que la precedente ne marche pas.**

### 8.1 Test LEDs (10 min)

Sketch simple dans `code/tests/test_leds/test_leds.ino` :
- Allume chaque LED successivement pendant 500 ms (LE1 -> LE2 -> LE3 -> LE4 -> LE5)
- Puis tout eteint
- Recommence en boucle

**Resultat attendu** : les 5 LEDs s'allument l'une apres l'autre, bien visibles. Si une LED ne s'allume pas -> cablage ou mauvaise pin PCF, voir avec Evan.

### 8.2 Test boutons (10 min)

Sketch qui lit les 3 boutons toutes les 100 ms et affiche dans Serial Monitor l'etat :
```
S2: 0 | S3: 0 | S4: 1   (S4 est presse)
```

Appuie sur chaque bouton, verifie que l'etat change bien de 0 a 1 pendant l'appui. Si tous restent a 0 -> pull-down ou cablage, voir avec Evan.

### 8.3 Test I2C moteurs (10 min)

Sketch `test_moteurs` qui fait avancer / stop / reculer en boucle.

**Resultat attendu** : le robot avance puis recule. Si un moteur tourne a l'envers, **inverse les 2 fils du moteur au niveau du L298N** (pas le code).

### 8.4 Test HC-SR04 (15 min)

Sketch `test_hcsr04`. Lit les 3 capteurs toutes les 500 ms et affiche les distances.

**Resultat attendu** : en posant la main a 10 cm du capteur, la distance lue est entre 9 et 11. Si lecture = 0 systematique -> TRIG ou ECHO mal cable.

### 8.5 Test encodeurs (20 min) — **switches ON, pas de Serial**

Methode : fais tourner les moteurs a `VITESSE_CROISIERE` pendant exactement 1 seconde. Apres arret, coupe les switches RX/TX, upload un mini-sketch qui affiche les valeurs finales des compteurs `ticks_gauche` et `ticks_droit` en Serial.

**Resultat attendu** : ~600-800 ticks par roue (cela depend de la vitesse reelle). Si 0 tick -> ISR ou cablage, debug avec Titouan.

### 8.6 Test mv_avancer_case (30 min)

Sketch qui appelle `hw_init()` puis `mv_avancer_case()` une seule fois, puis stop definitif.

Pose le robot au sol, marque la position de depart. Lance. Mesure la distance parcourue.

**Objectif** : 20 cm ± 1 cm. Si trop court ou trop long, ajuste `TICKS_PAR_CASE` dans `config.h` proportionnellement :

```
nouveau_TICKS = ancien_TICKS × (20 / distance_reelle_cm)
```

Refais 5 essais consecutifs. Quand tu as 5 essais dans la tolerance, c'est calibre.

### 8.7 Test mv_tourner_90 (30 min)

Meme demarche avec les rotations. Repere de depart (ligne au sol face a un mur), lance `mv_tourner_droite_90()`, mesure l'angle reel (rapporteur ou bien visuellement alignement avec un autre mur).

Ajuste `TICKS_PAR_90` de la meme facon, jusqu'a avoir 90° ± 3°. Fais-le pour les DEUX sens (droite et gauche) car les moteurs peuvent avoir des rendements legerement differents.

### 8.8 Test IR finish line (15 min)

Sketch qui lit `hw_read_finish_line()` toutes les 200 ms et allume LE5 si `true`.

Passe une bande reflechissante rouge devant le capteur -> LE5 doit s'allumer. Si l'inverse (LED allumee hors bande, eteinte sur bande), inverse le `== LOW` en `== HIGH` dans `hw_read_finish_line()`.

---

## 9. Test main droite complet (samedi soir / dimanche matin, 2h)

Une fois toutes les primitives calibrees :

1. Pose le robot a l'entree du labyrinthe
2. Flash `robot_main.ino`
3. Remets les switches RX/TX **ON** (encodeurs actifs)
4. Allume le switch S1 principal -> LE1 doit s'allumer
5. **Appuie sur S2** -> LE2 s'allume, le robot demarre
6. Le robot suit le mur de droite jusqu'a la ligne d'arrivee
7. Quand la ligne est detectee -> LE2 s'eteint, LE5 s'allume, moteurs stop

**Problemes classiques et solutions** :

| Symptome | Diagnostic probable | Action |
|---|---|---|
| LE1 ne s'allume pas au boot | `hw_init()` plante ou I2C ne repond pas | Scanner I2C (7.1), verifier alim |
| LE2 s'allume mais robot ne bouge pas | Moteurs ne recoivent pas la commande | Re-test 8.3, verifier PWM |
| Le robot devie en avancant | Mauvais centrage HC-SR04 | Ajuster `MARGE_CENTRAGE_CM` et `VITESSE_CORRECTION` |
| Le robot rentre dans le mur | `SEUIL_MUR_CM` trop petit OU HC-SR04 bruite | Augmenter seuil, verifier echo |
| Le robot tourne trop / pas assez | Calibration `TICKS_PAR_90` a refaire | Repeter 8.7 |
| LE5 ne s'allume jamais | Probleme IR finish ou logique inversee | Voir 8.8 |

**Committe sur Git regulierement** des que quelque chose marche :

```
git add .
git commit -m "Calibration mv_avancer_case: TICKS_PAR_CASE=780"
git push
```

---

## 10. Dimanche — Amelioration : correction sensorielle post-rotation

Si la main droite tourne basique, on ameliore la precision.

**Principe** : apres un `mv_tourner_90()`, le robot devrait etre parfaitement aligne avec les nouveaux murs. On verifie en lisant les HC-SR04 gauche et droit :
- Si les deux distances sont approximativement egales -> aligne, OK
- Si une difference > seuil -> corriger en tournant legerement dans le sens qui egalise

**Implementation** : ajouter une fonction `mv_align_on_walls()` dans `mouvements.cpp`, appelee apres chaque rotation dans `right_hand.cpp`.

Travaille dessus en fin de dimanche si le reste tourne.

---

## 11. Lundi 27 avril — Point de controle

**Avant la reunion du lundi, je dois voir sur GitHub** :

- [ ] `config.h` ajuste aux vraies valeurs du robot (entraxe, TICKS_PAR_CASE, TICKS_PAR_90 calibres)
- [ ] `hw_read_finish_line()` validee en test
- [ ] Test boutons et LEDs OK
- [ ] Au moins une **video courte (30s)** du robot qui fait un troncon du labyrinthe en main droite, avec sequence LE1 -> appui S2 -> LE2 -> robot roule -> LE5
- [ ] Commits reguliers dans la journee, messages clairs

**Si tu es bloque sur un point** : ne perds pas 2h seul. WhatsApp groupe au bout de 30 min maxi de blocage.

---

## 12. Commandes Git que tu vas utiliser

**Au debut de chaque session de travail** (recupere les modifs des autres) :
```
git pull
```

**Quand tu as fini une etape qui marche** :
```
git add .
git commit -m "Description courte de ce que tu as fait"
git push
```

**Si `git push` echoue avec "rejected"** -> fais `git pull` d'abord, puis retente `git push`.

**Si tu casses quelque chose et veux revenir a la derniere version qui marchait** :
```
git checkout .
```
(annule toutes les modifs non commitees)

---

## 13. Contacts

- WhatsApp groupe projet : **pour toute question, meme bete**.
- Titouan : dispo samedi-dimanche. Previens avant d'appeler.

Bon week-end. Fais en sorte que le robot roule lundi matin.
