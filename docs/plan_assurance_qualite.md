# Plan d'assurance qualité

## 1 Rôles et Responsabilités

### 1.1 Structure Organisationnelle

![[organigramme.png]]

**Direction de Projet**

- **Chef de Projet (CINDY)**
    - Supervision globale du projet
    - Coordination des équipes
    - Gestion des ressources
    - Reporting à la direction

**Équipes Fonctionnelles**

**Équipe Hardware**

- **Responsable Hardware (CINDY)**
    - Conception du distributeur
    - Intégration des capteurs
    - Tests matériels
    - Documentation technique

**Équipe Software**

- **Lead Développeur (AMIN)**
    - Architecture logicielle
    - Développement backend
    - Sécurité des données
    - Tests d'intégration

**Équipe Frontend**

- **Responsable Frontend (AHMAT)**
    - Interface utilisateur
    - Expérience utilisateur
    - Documentation utilisateur
    - Tests utilisateurs

**Équipe Qualité**

- **Responsable Qualité (AHMAT)**
    - Assurance qualité
    - Tests fonctionnels
    - Suivi des normes
    - Validation des livrables

**Équipe Sécurité**

- **Responsable Sécurité (DIEGO)**
    - Analyse des risques
    - Conformité RGPD
    - Performance
    - Tests de sécurité

**Équipe IA**

- **Responsable IA (OLIVIER)**
    - Développement des algorithmes d'apprentissage
    - Implémentation du système fédéré
    - Optimisation des modèles prédictifs
    - Analyse comportementale

**Équipe DevOps**

- **Responsable DevOps (GAEL)**
    - Intégration continue
    - Déploiement continu
    - Maintenance de l'infrastructure
    - Automatisation des processus

### 1.2 Matrice RACI

[Voir document séparé pour la matrice RACI détaillée]

### 1.3 Circuits de Validation

**Validation Technique**

1. Proposition technique
2. Revue par équipe concernée
3. Validation responsable technique
4. Approbation chef de projet
5. Documentation des décisions

**Validation Fonctionnelle**

1. Spécification fonctionnelle
2. Revue par équipe qualité
3. Tests utilisateurs
4. Validation responsable produit
5. Approbation finale

**Validation Qualité**

1. Exécution des tests
2. Analyse des résultats
3. Revue par équipe qualité
4. Validation responsable qualité
5. Approbation mise en production

## 2 Méthodologie et Outils

### 2.1 Approche de Développement

![[cycleEnV.png]]

Pour le projet PET FEEDER, une approche de développement en **Méthode V** sera adoptée, avec les caractéristiques suivantes :

**Phases descendantes (conception)**

- Analyse des besoins
- Spécifications fonctionnelles
- Conception globale
- Conception détaillée

**Phases ascendantes (validation)**

- Tests unitaires
- Tests d'intégration
- Tests système
- Tests d'acceptation

**Avantages de la méthode en V pour ce projet**

- Rigueur dans la définition des livrables à chaque étape
- Validation progressive du système
- Traçabilité entre les exigences et les tests
- Visibilité claire sur l'avancement du projet
- Adéquation avec les exigences de qualité et de sécurité

### 2.2 Outils de Gestion et Développement

**Gestion de Projet**

- Jira : Suivi des tâches, backlog, sprints et reporting, planification détaillée et suivi des jalons
- Confluence : Documentation collaborative du projet
- Google Docs : Partage de documents 

**Développement Logiciel**

- GitHub : Gestion de code source et versioning
- Jenkins : Intégration et déploiement continus
- SonarQube : Analyse de la qualité du code
- Docker : Conteneurisation pour le déploiement

**Design et UX**

- Figma : Conception des interfaces utilisateur
- Adobe XD : Prototypage interactif
- InVision : Tests utilisateurs et feedback

**Tests et Qualité**

- JUnit/TestNG : Tests unitaires
- Selenium : Tests d'interface utilisateur
- Postman : Tests d'API
- LoadRunner : Tests de performance
- OWASP ZAP : Tests de sécurité

**Communication**

- Microsoft Teams : Communication d'équipe et réunions et communication quotidienne et alertes
- Email : Communications formelles et externes

**Documentation**

- Markdown : Documentation technique
- Swagger : Documentation d'API

## 3 Planification

### 3.1 Calendrier Détaillé

Le projet PET FEEDER suivra le calendrier détaillé présenté dans le diagramme de Gantt, avec les phases principales suivantes :

**Phase 1 : Initialisation** (01/01/2025 - 30/01/2025)

- Étude de faisabilité
- Constitution des équipes
- Définition du périmètre

**Phase 2 : Analyse des exigences** (31/01/2025 - 11/03/2025)

- Recueil des besoins
- Élaboration des spécifications fonctionnelles
- Validation des exigences

**Phase 3 : Planification du projet** (12/03/2025 - 10/04/2025)

- Élaboration du plan de développement
- Définition des ressources nécessaires
- Établissement du calendrier détaillé

**Phase 4 : Documentation** (31/01/2025 - 30/05/2025)

- Rédaction continue des documents de projet
- Mise à jour des spécifications
- Documentation technique

**Phase 5 : Développement Hardware** (31/05/2025 - 08/12/2025)

- Conception hardware
- Sélection des composants
- Développement du prototype
- Tests matériels

**Phase 6 : Développement Software** (31/05/2025 - 27/01/2026)

- Conception de l'architecture
- Développement backend
- Implémentation du machine learning
- Système d'apprentissage fédéré

**Phase 7 : Expérience Utilisateur** (31/05/2025 - 27/01/2026)

- Conception UI/UX
- Développement de l'application mobile
- Tests utilisateurs

**Phase 8 : Intégration et Tests** (22/11/2025 - 10/04/2026)

- Intégration hardware-software
- Tests système
- Audit de sécurité
- Tests de performance
- Assurance qualité

**Phase 9 : Déploiement** (01/04/2026 - 01/06/2026)

- Tests pilotes
- Documentation finale
- Lancement du produit

### 3.2 Jalons Clés
TODO

| Jalon | Description                                      | Date       |
| ----- | ------------------------------------------------ | ---------- |
| J1    | Validation du cahier des charges                 | 01/07/2025 |
| J2    | Approbation des spécifications fonctionnelles    | 01/07/2025 |
| J3    | Finalisation du plan de développement            | 01/07/2025 |
| J4    | Revue de conception hardware et software         | 01/09/2025 |
| J5    | Premier prototype hardware fonctionnel           | 01/10/2025 |
| J6    | Validation du système IA et apprentissage fédéré | 01/02/2026 |
| J7    | Intégration hardware-software complétée          | 01/03/2026 |
| J8    | Tests système validés                            | 01/04/2026 |
| J9    | Approbation finale qualité et sécurité           | 01/05/2026 |
| J10   | Lancement                                        | 01/06/2026 |

## 4 Stratégie de Tests

- **Test unitaire** : 
	Teste une petite partie du code, souvent une seule fonction ou méthode, pour vérifier qu’elle fonctionne correctement de manière isolée.
- **Test d’intégration** : 
	Vérifie que plusieurs composants ou modules fonctionnent bien ensemble (par exemple, une base de données qui communique avec une API).
- **Test fonctionnel** : 
	Valide que le logiciel répond bien aux exigences fonctionnelles, en testant les fonctionnalités du point de vue de l'utilisateur.
- **Test de régression** : 
	S’assure que les modifications du code (comme des ajouts ou corrections) n’ont pas cassé des fonctionnalités qui marchaient auparavant.
### 4.1 Tests Unitaires

- **Objectif** : Vérifier le fonctionnement individuel de chaque composant
- **Responsable** : Équipes de développement (Hardware et Software)
- **Outils** : JUnit, Arduino Test Suite
- **Critères de succès** : Couverture de code >75%, 0 erreur bloquante

### 4.2 Tests d'Intégration

- **Objectif** : Vérifier l'interaction entre les différents composants
- **Responsable** : Équipe d'intégration
- **Outils** : Jenkins, outils de test d'intégration personnalisés
- **Critères de succès** : Interfaces conformes aux spécifications, communication fluide entre composants

### 4.3 Tests Fonctionnels

- **Objectif** : Vérifier que le système répond aux exigences fonctionnelles
- **Responsable** : Équipe Qualité
- **Outils** : Selenium, TestNG, outils de test manuels
- **Critères de succès** : 100% des fonctionnalités critiques validées, <5% d'anomalies mineures

### 4.4 Tests de Régression

- **Objectif** : S'assurer que les nouvelles modifications n'impactent pas les fonctionnalités existantes
- **Responsable** : Équipe Qualité
- **Outils** : Tests automatisés, CI/CD pipeline
- **Fréquence** : À chaque itération majeure et avant chaque release
- **Critères de succès** : Pas de régression fonctionnelle

## 5 Documentation

### 5.1 Documentation Technique (AMIN)

- Architecture système
- Spécifications techniques détaillées
- Guides d'installation et de configuration
- Documentation API
- Documents de maintenance
- Procédures de déploiement
- Schémas et diagrammes techniques
- Documentation des algorithmes d'IA

### 5.2 Documentation Utilisateur (AHMAT)

- Guide d'utilisation
- FAQ
- Procédures d'installation
- Guide de dépannage
- Documentation des fonctionnalités

## 6. Gestion des Risques

### 6.1 Identification des risques

| ID  | Risque                                      | Probabilité | Impact   | Criticité |
| --- | ------------------------------------------- | ----------- | -------- | --------- |
| R1  | Retard dans le développement hardware       | Moyenne     | Élevé    | Élevée    |
| R2  | Précision insuffisante des capteurs         | Moyenne     | Élevé    | Élevée    |
| R3  | Problèmes d'autonomie énergétique           | Faible      | Moyen    | Moyenne   |
| R4  | Difficultés d'intégration hardware/software | Moyenne     | Élevé    | Élevée    |
| R5  | Performance insuffisante des algorithmes ML | Moyenne     | Élevé    | Élevée    |
| R6  | Problèmes de connectivité Wi-Fi             | Élevée      | Moyen    | Élevée    |
| R7  | Failles de sécurité                         | Faible      | Critique | Élevée    |
| R8  | Non-conformité RGPD                         | Faible      | Critique | Élevée    |
| R9  | Expérience utilisateur complexe             | Moyenne     | Élevé    | Élevée    |
| R10 | Dépassement budgétaire                      | Moyenne     | Élevé    | Élevée    |

### 6.2 Plans d'atténuation

**R1 : Retard dans le développement hardware**

- Implémentation d'une marge temporelle dans le planning
- Approche modulaire permettant le développement parallèle

**R2 : Précision insuffisante des capteurs**

- Tests exhaustifs en conditions réelles durant la phase prototype
- Redondance des capteurs critiques
- Algorithmes de calibrage adaptatifs

**R4 : Difficultés d'intégration hardware/software**

- Définition précise des interfaces dès la phase de conception
- Développement d'émulateurs logiciels pour tests précoces

**R5 : Performance insuffisante des algorithmes ML**

- Définition de métriques de performance claires
- Approche évolutive commençant par algorithmes simples
- Constitution d'un jeu de données représentatif pour entraînement

**R6 : Problèmes de connectivité Wi-Fi**

- Implémentation d'un mode hors-ligne robuste
- Mécanismes de reconnexion automatique
- Tests en environnements variés (différents routeurs, interférences)

**R7 : Failles de sécurité**

- Audits de sécurité réguliers
- Tests de pénétration par équipe externe
- Mise en place processus de correction rapide

## 7 Communication

### 7.1 Canaux

- **Réunions d'équipe** : Microsoft Teams
- **Communication quotidienne** : Microsoft Teams
- **Documentation projet** : Confluence
- **Suivi des tâches** : Jira
- **Communications formelles** : Email
- **Partage de fichiers** : Google Docs

### 7.2 Fréquence des réunions

- **Réunion d'équipe** : 1 heure, hebdomadaire
- **Revue de sprint** : 2 heures, bi-mensuelle
- **Rétrospective** : 1 heure, bi-mensuelle

### 7.3 Outils collaboratifs

- **Gestion de projet** : Jira
- **Gestion documentaire** : Confluence
- **Gestion du code** : GitHub, GitLab
- **Communication** : Microsoft Teams
- **Design** : Figma

## 8. Annexes

### 8.1 Glossaire

|Terme|Définition|
|---|---|
|API|Application Programming Interface|
|CI/CD|Continuous Integration/Continuous Deployment|
|DAST|Dynamic Application Security Testing|
|DevSecOps|Development, Security, and Operations|
|EBIOS|Expression des Besoins et Identification des Objectifs de Sécurité|
|Edge Computing|Traitement des données au plus près de leur source|
|Federated Learning|Apprentissage fédéré, technique d'IA préservant la confidentialité|
|GDPR/RGPD|General Data Protection Regulation/Règlement Général sur la Protection des Données|
|HSM|Hardware Security Module|
|IoT|Internet of Things|
|JWT|JSON Web Token|
|ML|Machine Learning|
|MQTT|Message Queuing Telemetry Transport|
|OAuth|Open Authorization|
|OTA|Over-The-Air (mise à jour à distance)|
|RBAC|Role-Based Access Control|
|SAST|Static Application Security Testing|
|STRIDE|Spoofing, Tampering, Repudiation, Information disclosure, Denial of service, Elevation of privilege|
|TLS|Transport Layer Security|
