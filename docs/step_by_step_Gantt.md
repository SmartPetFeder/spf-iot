# Step by Step Gantt

## IOT

### Conception et prototype
 
- **Conception du système de distribution**
    - Modélisation du mécanisme de distribution précise
    - Calcul des rapports de transmission pour le moteur
    - Conception du circuit imprimé (PCB)
- **Sélection et intégration des capteurs**
    - Tests de précision des cellules de charge
    - Calibration des capteurs de niveau
    - Positionnement optimal des capteurs de présence
- **Intégration du moteur pas à pas**
    - Circuit de contrôle avec protection
    - Algorithme de contrôle précis
    - Système de détection des blocages
- **Développement du prototype**
    - Conception et impression 3D des pièces mécaniques
    - Assemblage du prototype fonctionnel
    - Tests préliminaires

### Développement du firmware

- **Mise en place de l'environnement de développement**
    - Configuration ESP-IDF ou Arduino IDE avec extensions
    - Création de la structure du projet
    - Configuration des dépendances et bibliothèques
- **Implémentation des modules de base**
    - Contrôle des périphériques (moteur, capteurs)
    - Stockage local des paramètres
    - Gestion de l'énergie et de la batterie
- **Implémentation de la connectivité MQTT**
    - Configuration du client MQTT
    - Gestion des topics et QoS
    - Mécanismes de reconnexion automatique et LWT (Last Will and Testament)
    - Mode hors-ligne et synchronisation différée
- **Développement des algorithmes métier**
    - Logique de planification des repas
    - Algorithme de distribution précise
    - Détection locale d'anomalies
    - Edge computing pour réduction des données
- **Implémentation de la sécurité**
    - Chiffrement des communications
    - Authentification sécurisée
    - Protection contre les accès non autorisés

### Développement de l'application mobile - IOT

- **Configuration de l'environnement React Native**
    - Mise en place du projet
    - Installation des dépendances MQTT
- **Développement de l'interface utilisateur**
    - Écran de tableau de bord principal
    - Configuration des profils animaux
    - Planification des repas
    - Visualisation des données et statistiques
- **Implémentation du client MQTT**
    - Configuration de la connexion au broker
    - Gestion des abonnements aux topics pertinents
    - Traitement des messages reçus
    - Envoi des commandes au dispositif
- **Fonctionnalités avancées**
    - Notifications push pour alertes
    - Visualisation graphique des tendances
    - Contrôle à distance des distributions
    - Partage d'accès avec d'autres utilisateurs

---

## Backend

### Architecture et Infrastructure

- **Conception de l'architecture backend**
	- Définition des microservices nécessaires
	- Configuration de la base de données (PostgreSQL pour utilisateurs, TimescaleDB pour séries temporelles, Redis pour état distributeur)

### API et Services

- **Développement de l'API RESTful**
	- Implémentation des endpoints API conformes aux exigences
	- Configuration de l'API Gateway
	- Gestion des réponses et erreurs
- **Système d'authentification**
	- Implémentation de l'authentification JWT
	- Intégration OAuth2 pour authentification tierce
	- Mise en place du RBAC (Role-Based Access Control)
- **Services de gestion des utilisateurs**
	- CRUD des profils utilisateur et animal
	- Gestion des permissions et accès
	- Configuration des préférences utilisateur
- **Services de gestion des appareils**
	- Enregistrement et appairage des distributeurs
	- Gestion des états et configurations
	- Suivi des métriques et diagnostics
- **Système de notifications**
	- Configuration Firebase Cloud Messaging
	- Gestion des alertes et rappels
	- Types de notifications (distribution réussie, niveau bas, anomalies)

### Communication IoT

- **Configuration MQTT**
	- Mise en place du broker MQTT
	- Gestion des topics et QoS
	- Authentification et sécurité des communications
- **Services de messagerie**
	- Configuration RabbitMQ pour communication inter-services
	- Gestion des files d'attente et messages asynchrones
- **API bidirectionnelle**
	- Services d'écoute des données capteurs
	- Envoi des commandes au distributeur
	- Gestion du mode hors-ligne et synchronisation

### Traitement des données

- **Stockage sécurisé des données**
	- Implémentation du chiffrement des données au repos
	- Configuration des politiques de rétention (RGPD)
	- Monitoring des bases de données
- **Services d'analyse des données**
	- Collecte et traitement des données capteurs
	- Calcul des statistiques et métriques
	- Détection des anomalies basiques
- **Systèmes de rapports et statistiques**
	- Génération des rapports quotidiens/hebdomadaires
	- Exports des données pour vétérinaires
	- Visualisations des tendances
- **Mécanisme de synchronisation**
	- Gestion du cache et synchronisation offline
	- Réplication des données critiques
- Gestion des conflits de synchronisation

### Services d'alerte

- **Système d'alertes simple**
	- Configuration des seuils d'alerte
	- Implémentation des règles d'alerte (niveau<20%, dysfonctionnements)
	- Gestion des priorités et escalade

---

## Frontend Mobile

### Développement Mobile

- Implémentation de l'interface utilisateur
- Développement des écrans de programmation des repas
- Création des visualisations de données et statistiques
- Implémentation du système de notifications
- Développement des fonctionnalités de contrôle à distance

### Fonctionnalités avancées

- Implémentation du tableau de bord de santé animale
- Création des visualisations graphiques des tendances

### Tests et optimisation

- Tests d'utilisabilité
- Optimisation des performances
- Tests cross-platform
- Validation de l'accessibilité

---

## Intelligence Artificielle

### Fondations

- Mise en place de l'infrastructure de collecte de données
- Développement de la base de données locale
- Création d'une interface de configuration de base
- Définition des métriques fondamentales à surveiller

### Algorithme de base

- Développement de l'algorithme statistique de détection
- Création du système de seuils adaptés selon le profil animal
- Implémentation des premières alertes
- Tests internes du système

### Interface et expérience utilisateur
- Création de visualisations simples des données collectées
- Amélioration du système de notification
- Tests avec un groupe restreint d'utilisateurs

### Optimisation et déploiement

- Ajustements basés sur les retours utilisateurs
- Optimisation des performances et de la fiabilité
- Tests à plus grande échelle

---

## DevOps

### Infrastructure de développement

- Créer la configuration Docker-Compose pour tous les microservices
- Configurer les volumes de persistance pour les services de base de données
- Configurer le réseau entre conteneurs et exposer les ports nécessaires
- Implémenter la gestion des variables d'environnement

### Chaîne CI/CD

- Installer et configurer le serveur Jenkins avec les plugins nécessaires
- Créer l'intégration webhook GitHub pour les builds automatisés
- Développer le Jenkinsfile avec les étapes pour la compilation, les tests et le déploiement
- Implémenter la gestion des artefacts pour les images Docker

### Monitoring et maintenance
- Implémentation des systèmes de logging
- Configuration des alertes et notifications
- Mise en place des tableaux de bord de surveillance
- Développement des scripts d'automatisation

### Performance
- Optimisation des performances cloud
- Configuration du scaling automatique
- Optimisation des requêtes base de données
- Tests de charge et de stress

---

## Cybersécurité

### Fondations de Sécurité

- Définition précise des actifs sensibles du système
- Première modélisation des menaces potentielles (méthodologie STRIDE)
- Identification des exigences de sécurité minimales
- Mise en place de l'authentification de base (Keycloak)
- Implémentation initiale des tokens JWT
- Configuration du chiffrement TLS minimal

### Sécurisation Initiale

- Configuration des règles de firewall de base pour les clusters K3S
- Mise en place d'un logging initial (ELK Stack)
- Première configuration de l'authentification centralisée (LDAP, Keycloak)
- Tests basiques de pénétration (Metasploit, Burp Suite)
- Première revue de configuration de sécurité
- Mise en place d'un premier mécanisme de protection contre les injections SQL

### Protection des données

- Implémentation de la minimisation des données (RGPD)
- Configuration du chiffrement des données au repos
- Développement des mécanismes de consentement
- Mise en place des procédures de suppression des données

### Tests et audit

- Réalisation de tests d'intrusion avancés
- Analyse statique et dynamique du code
- Vérification de la conformité RGPD
- Mise en place d'un processus de security by design
