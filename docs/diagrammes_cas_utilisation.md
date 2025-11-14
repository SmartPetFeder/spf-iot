# Diagramme de cas d'utilisation

Voici le diagramme de cas d'utilisation, centré sur les trois acteurs principaux que vous avez demandés :

1. **Propriétaire** : Il s'agit de l'utilisateur principal du système qui :
    - Configure initialement le dispositif
    - Crée et gère les profils des animaux
    - Programme les repas
    - Surveille son animal à distance
    - Consulte les analyses comportementales
    - Reçoit des alertes
    - Effectue la maintenance
    - Approuve les mises à jour logicielles
2. **Animal** : C'est l'utilisateur final du dispositif qui :
    - Se nourrit via la distribution automatique
    - Est observé par le système de surveillance
    - Génère des données pour l'analyse comportementale
3. **Support Technique** : Il intervient pour :
    - Assister le propriétaire lors de la configuration initiale
    - Guider pour la maintenance du système
    - Déployer les mises à jour logicielles
    - Effectuer des diagnostics à distance en cas de problème

Le diagramme montre également quelques interactions entre ces cas d'utilisation, comme la notification d'alertes au propriétaire ou la résolution de problèmes par le support technique.

Ce diagramme permet de visualiser clairement les principales interactions entre les trois acteurs clés et le système Smart Pet Feeder, ce qui est utile pour communiquer la vision globale du projet. 

```mermaid
graph TD
    subgraph Acteurs
    A[Propriétaire] 
    B[Animal]
    C[Support Technique]
    end
    
    subgraph "Système Smart Pet Feeder"
    UC1[Configuration initiale]
    UC2[Gestion des profils animaux]
    UC3[Programmation des repas]
    UC4[Distribution automatique]
    UC5[Surveillance à distance]
    UC6[Analyse comportementale]
    UC7[Réception des alertes]
    UC8[Maintenance du système]
    UC9[Mise à jour logicielle]
    UC10[Diagnostic à distance]
    end
    
    A -->|Configure| UC1
    A -->|Crée et gère| UC2
    A -->|Définit| UC3
    A -->|Surveille via| UC5
    A -->|Consulte| UC6
    A -->|Reçoit| UC7
    A -->|Effectue| UC8
    A -->|Approuve| UC9
    
    B -->|Se nourrit via| UC4
    B -->|Est observé par| UC5
    B -->|Génère données pour| UC6
    
    C -->|Assiste pour| UC1
    C -->|Guide pour| UC8
    C -->|Déploie| UC9
    C -->|Effectue| UC10
    
    UC4 -->|Alimente| B
    UC7 -->|Notifie| A
    UC10 -->|Résout problèmes pour| A
```

---
# Flux utilisateur 

**Flux Utilisateur** - Ce diagramme illustre le parcours d'un utilisateur depuis l'achat du dispositif jusqu'à son utilisation quotidienne, incluant les points de décision et les boucles de feedback. Il couvre la configuration initiale puis les différentes situations rencontrées en utilisation normale.


```mermaid
flowchart TD
    Start([Début]) --> A[Achat du Smart Pet Feeder]
    A --> B[Téléchargement de l'application]
    B --> C[Création du compte]
    C --> D[Configuration WiFi du dispositif]
    D --> E{Connexion réussie?}
    E -->|Non| F[Diagnostic et résolution des problèmes]
    F --> D
    E -->|Oui| G[Création du profil animal]
    G --> H[Configuration des horaires de repas]
    H --> I[Test de distribution]
    I --> J{Test réussi?}
    J -->|Non| K[Ajustement des paramètres]
    K --> I
    J -->|Oui| L[Système opérationnel]
    
    L --> M[Monitoring quotidien]
    
    M --> N{Heure du repas?}
    N -->|Oui| O[Remplissage du réservoir]
    O --> M
    N -->|Non| M
    
    M --> P{Alerte comportementale?}
    P -->|Oui| Q[Analyse de l'alerte]
    Q --> R{Intervention nécessaire?}
    R -->|Oui| S[Action corrective]
    S --> M
    R -->|Non| M
    P -->|Non| M
    
    M --> T{Maintenance nécessaire?}
    T -->|Oui| U[Procédure de maintenance]
    U --> M
    T -->|Non| M
    
    M --> V{Mise à jour disponible?}
    V -->|Oui| W[Installation de la mise à jour]
    W --> M
    V -->|Non| M
```

---

# Flux de navigation entre les différents écrans de l'application 

Voici un diagramme Mermaid qui illustre le flux de navigation entre les différents écrans de l'application PET FEEDER:

1. **Phase d'authentification**:
    - L'utilisateur commence à la page de connexion
    - Il peut passer à la création de compte s'il est nouveau
    - Après inscription, il est dirigé vers l'ajout d'animal
    - Une fois connecté, il accède à l'écran d'accueil
2. **Navigation principale**:
    - Les quatre écrans principaux sont accessibles via la barre de navigation
    - Accueil ↔ Planning ↔ Analyse ↔ Réglages (navigation circulaire)
3. **Fonctionnalités spécifiques**:
    - Le bouton central de distribution est accessible depuis tous les écrans principaux
    - L'écran de planning permet d'ouvrir le modal d'ajout de repas
    - L'écran d'ajout d'animal permet d'accéder à l'aide sur le niveau d'activité

Ce diagramme montre clairement comment l'utilisateur peut naviguer entre les différents écrans et fonctionnalités de l'application, avec une structure logique qui facilite l'accès aux fonctions principales.

```mermaid
flowchart TD
    %% Nodes
    Login[Connexion] 
    Signup[Création de compte]
    AddPet[Ajout d'animal]
    Home[Accueil]
    Planning[Planning]
    AddMeal[Ajouter un repas]
    Analytics[Analyse]
    Settings[Réglages]
    FeedNow([Distribution manuelle])
    
    %% Styles
    classDef authScreen fill:#E8F4F8,stroke:#2ABFCF,stroke-width:2px
    classDef mainScreen fill:#F0F6F0,stroke:#3ED598,stroke-width:2px
    classDef modalScreen fill:#FFF6F2,stroke:#FF8966,stroke-width:2px
    classDef actionButton fill:#FF8966,stroke:#FF8966,color:#FFFFFF,stroke-width:2px
    
    %% Apply styles
    class Login,Signup,AddPet authScreen
    class Home,Planning,Analytics,Settings mainScreen
    class AddMeal,ActivityLevel modalScreen
    class FeedNow actionButton
    
    %% Authentication flow
    Login -->|"Créer un compte"| Signup
    Signup -->|"Connexion"| Login
    Signup -->|"Succès"| AddPet
    
    %% Main navigation
    AddPet -->|"Confirmer"| Home
    Login -->|"Authentification réussie"| Home
    
    %% Tab bar navigation
    Home <-->|"Barre de navigation"| Planning
    Planning <-->|"Barre de navigation"| Analytics
    Analytics <-->|"Barre de navigation"| Settings
    Settings <-->|"Barre de navigation"| Home
    
    %% Central button
    Home -.->|"Bouton central"| FeedNow
    Planning -.->|"Bouton central"| FeedNow
    Analytics -.->|"Bouton central"| FeedNow
    Settings -.->|"Bouton central"| FeedNow
    
    %% Modals
    Planning -->|"Ajouter un repas"| AddMeal
    AddMeal -->|"Confirmer/Annuler"| Planning
```

---
# Diagramme d'architecture système

Ce diagramme représente l'architecture complète du système Smart Pet Feeder, organisée en 4 sections principales qui interagissent entre elles:

1. Dispositif Smart Pet Feeder (Matériel)
	C'est le dispositif physique installé chez l'utilisateur:
	
	- **Réservoir de nourriture (A)**: Stocke les croquettes ou la nourriture pour l'animal.
	- **Système de distribution (B)**: Mécanisme qui libère la nourriture du réservoir vers le bol.
	- **Capteurs (C)**: Ensemble de capteurs qui surveillent divers paramètres (niveau de nourriture, présence de l'animal, comportement, etc.).
	- **Moteur et mécanismes (E)**: Actionneurs qui contrôlent physiquement la distribution de nourriture.
	- **Module WiFi (G)**: Assure la connectivité avec internet et permet la communication avec le cloud.
	- **Unité de traitement Edge (H)**: Micro-ordinateur embarqué qui traite les données localement avant transmission.
	- **Batterie de secours (I)**: Alimentation de secours en cas de coupure électrique.
	
	Les flèches montrent que le réservoir alimente le système de distribution, qui est actionné par les moteurs. Les capteurs envoient leurs données à l'unité de traitement edge, qui communique avec le cloud via le module WiFi.

2. Cloud & Backend (Services distants)
	C'est l'infrastructure serveur qui prend en charge le traitement avancé des données:
	
	- **API Gateway (J)**: Point d'entrée central pour toutes les communications avec le backend.
	- **Service d'authentification (K)**: Gère la sécurité et l'authentification des utilisateurs.
	- **Base de données utilisateurs (L)**: Stocke les informations des propriétaires et leurs préférences.
	- **Stockage des données d'alimentation (M)**: Conserve l'historique complet des distributions et comportements alimentaires.
	- **Système d'apprentissage fédéré (N)**: Permet d'améliorer les modèles d'IA sans partager les données brutes des utilisateurs.
	- **Moteur d'analyse prédictive (O)**: Analyse les tendances et détecte les anomalies alimentaires.
	- **Service de notifications (P)**: Gère l'envoi des alertes et rappels aux utilisateurs.
	
	La communication bidirectionnelle entre l'API Gateway et le module WiFi du dispositif montre que les données circulent dans les deux sens.

3. Application Mobile (Interface utilisateur)
	C'est l'application que le propriétaire utilise pour contrôler le système:
	
	- **Interface utilisateur (Q)**: L'écran principal que l'utilisateur voit sur son smartphone.
	- **Module de configuration (R)**: Permet de paramétrer les horaires et quantités de nourriture.
	- **Tableau de bord analytique (S)**: Affiche les statistiques et tendances de l'alimentation.
	- **Gestionnaire de notifications (U)**: Reçoit et affiche les alertes du système.
	- **Contrôle à distance (V)**: Permet de déclencher manuellement une distribution à distance.
	
	L'application communique avec le backend via l'API Gateway, assurant une interaction fluide entre l'utilisateur et le dispositif.

4. Intégrations (Optionnelles)
	- **Systèmes domotiques (X)**: Connexion possible avec d'autres dispositifs connectés de la maison (comme les assistants vocaux).

```mermaid
flowchart TD

    subgraph "Dispositif Smart Pet Feeder"

        A[Réservoir de nourriture]

        B[Système de distribution]

        C[Capteurs]

        E[Moteur et mécanismes]

        G[Module WiFi]

        H[Unité de traitement Edge]

        I[Batterie de secours]

    end

    subgraph "Cloud & Backend"

        J[API Gateway]

        K[Service d'authentification]

        L[Base de données utilisateurs]

        M[Stockage des données d'alimentation]

        N[Système d'apprentissage fédéré]

        O[Moteur d'analyse prédictive]

        P[Service de notifications]

    end

    subgraph "Application Mobile"

        Q[Interface utilisateur]

        R[Module de configuration]

        S[Tableau de bord analytique]

        U[Gestionnaire de notifications]

        V[Contrôle à distance]

    end

    subgraph "Intégrations (maybe)"

        X[Systèmes domotiques]

    end

    A --> B

    B --> E

    C --> H

    H --> G

    G <--> J

    J <--> K

    J <--> L

    J <--> M

    M <--> N

    N <--> O

    O --> P

    J <--> Q

    Q --> R

    Q --> S

    Q --> U

    Q --> V

    J <--> X

    E --> B

    P --> U

    H --> I
```