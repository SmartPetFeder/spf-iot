# Diagrammes de séquence pour les principaux cas d'utilisation

Cette section présente les diagrammes de séquence détaillés pour les principaux cas d'utilisation du système PET FEEDER. Ces diagrammes illustrent les interactions entre les différents acteurs et composants du système, permettant de visualiser clairement le flux d'informations et les séquences d'actions.

## UC1 : Configuration initiale du distributeur

Ce diagramme illustre le processus d'onboarding complet, depuis le téléchargement de l'application jusqu'à la mise en service du distributeur.

```mermaid
sequenceDiagram
    actor U as Utilisateur
    participant A as Application
    participant D as Distributeur
    participant C as Cloud Service
    
    U->>A: Télécharge et lance l'application
    A->>U: Affiche écran de création de compte
    U->>A: Saisit informations (email, mot de passe)
    A->>C: Transmet informations d'inscription
    C->>A: Confirme création de compte
    
    A->>U: Affiche écran de connexion distributeur
    U->>D: Allume le distributeur (bouton physique)
    D->>D: Entre en mode configuration (LED clignotante)
    
    A->>U: Guide de connexion Wi-Fi
    U->>A: Sélectionne réseau Wi-Fi domestique
    U->>A: Saisit mot de passe Wi-Fi
    A->>D: Transmet informations Wi-Fi (via Bluetooth)
    D->>D: Tente connexion au réseau
    D->>A: Confirme connexion réussie
    
    A->>U: Guide de configuration animal
    U->>A: Saisit informations animal (nom, âge, poids, race)
    A->>C: Enregistre profil animal
    C->>A: Propose planning alimentaire recommandé
    A->>U: Affiche planning recommandé
    
    U->>A: Ajuste planning si nécessaire
    A->>D: Transmet planning alimentaire
    D->>D: Enregistre configuration
    
    A->>U: Guide de calibrage réservoir
    U->>D: Remplit le réservoir de croquettes
    U->>A: Confirme remplissage
    A->>D: Commande calibrage
    D->>D: Effectue calibrage (poids, niveau)
    D->>A: Transmet données calibrage
    
    A->>U: Configuration terminée
    A->>C: Synchronise données complètes
    C->>C: Initialise modèle IA pour cet animal
    C->>A: Confirme initialisation complète
```

**Points clés :**

- Création du compte utilisateur et enregistrement sécurisé
- Configuration Wi-Fi via Bluetooth pour simplifier l'expérience utilisateur
- Personnalisation du profil de l'animal avec recommandations automatiques
- Calibrage initial du système pour garantir la précision des distributions
- Initialisation du modèle d'IA personnalisé dans le cloud

## UC2 : Distribution programmée

Ce diagramme présente le fonctionnement d'une distribution automatique programmée, avec toutes les vérifications et les actions associées.

```mermaid
sequenceDiagram
    participant D as Distributeur
    participant M as Module contrôle
    participant C as Capteurs
    participant S as Système IA local
    participant A as Application
    participant CL as Cloud
    
    Note over D: Heure programmée atteinte
    
    D->>D: Vérifie planning de distribution
    D->>C: Vérifie niveau de croquettes
    C->>D: Retourne niveau actuel
    
    alt Niveau suffisant
        D->>M: Commande distribution
        M->>M: Active mécanisme de distribution
        M->>C: Demande mesure portion
        C->>M: Confirme poids distribué
        
        alt Distribution conforme
            M->>D: Confirme distribution réussie
            D->>A: Notification distribution réussie
            D->>C: Active capteurs présence animal
            
            alt Animal détecté
                C->>D: Signale présence animal
                D->>C: Mesure consommation temps réel
                C->>D: Transmet données consommation
                D->>S: Analyse comportement alimentaire
                
                alt Comportement normal
                    S->>D: Confirme comportement habituel
                else Anomalie détectée
                    S->>D: Signale anomalie comportementale
                    D->>A: Alerte anomalie comportementale
                end
                
                D->>CL: Transmet données anonymisées (si autorisé)
                CL->>CL: Intègre données au modèle fédéré
            else Animal non détecté après délai
                C->>D: Aucune présence détectée
                D->>A: Notification nourriture non consommée
            end
            
        else Distribution incomplète
            M->>D: Signale anomalie distribution
            D->>M: Tentative supplémentaire
            
            alt Réussite seconde tentative
                M->>D: Confirme distribution réussie
            else Échec persistant
                M->>D: Signale échec distribution
                D->>A: Alerte problème distribution
            end
        end
        
    else Niveau insuffisant
        D->>A: Alerte niveau critique
    end
    
    D->>D: Met à jour historique distributions
    D->>CL: Synchronise données (périodique)
    CL->>D: Mise à jour modèle IA (si disponible)
```

**Points clés :**

- Vérifications préalables (niveau suffisant, état du système)
- Mécanisme de distribution avec contrôle de précision
- Détection de la présence de l'animal et de son comportement alimentaire
- Gestion des anomalies (distribution incomplète, comportement inhabituel)
- Transmission des données anonymisées pour l'apprentissage fédéré
- Synchronisation périodique avec le cloud pour mises à jour du modèle

## UC3 : Distribution manuelle

Ce diagramme décrit le processus de déclenchement manuel d'une distribution par l'utilisateur via l'application.

```mermaid
sequenceDiagram
    actor U as Utilisateur
    participant A as Application
    participant D as Distributeur
    participant C as Capteurs
    participant S as Système IA local
    
    U->>A: Demande distribution manuelle
    A->>U: Affiche options de portion
    U->>A: Sélectionne quantité
    A->>A: Vérifie limites quotidiennes
    
    alt Dans les limites recommandées
        A->>U: Confirme demande
    else Dépassement limites
        A->>U: Avertissement dépassement
        U->>A: Confirme malgré avertissement
    end
    
    A->>D: Transmet commande distribution
    D->>C: Vérifie niveau de croquettes
    C->>D: Retourne niveau actuel
    
    alt Niveau suffisant
        D->>D: Active mécanisme de distribution
        D->>C: Demande mesure portion
        C->>D: Confirme poids distribué
        D->>A: Notification distribution réussie
        A->>U: Affiche confirmation
        
        D->>C: Active capteurs présence animal
        C->>D: Détection consommation
        D->>S: Enregistre données comportementales
        S->>S: Met à jour modèle local
        
        D->>A: Transmet données consommation
        A->>U: Affiche mise à jour consommation
        
    else Niveau insuffisant
        D->>A: Signale niveau insuffisant
        A->>U: Notification échec et niveau bas
    end
    
    D->>D: Met à jour historique et quotas journaliers
```

**Points clés :**

- Vérification des limites quotidiennes recommandées
- Avertissement en cas de dépassement des quantités conseillées
- Confirmation visuelle de la distribution pour l'utilisateur
- Mise à jour en temps réel des données de consommation
- Enregistrement dans l'historique pour analyse ultérieure

## UC4 : Analyse des données de consommation

Ce diagramme illustre le processus d'analyse approfondie des données de consommation et la génération d'insights pour l'utilisateur.

```mermaid
sequenceDiagram
    actor U as Utilisateur
    participant A as Application
    participant C as Cloud Service
    participant ML as Système ML Cloud
    participant D as Distributeur
    
    U->>A: Accède à la section Analyses
    A->>U: Affiche options d'analyse
    U->>A: Sélectionne période (ex: mois)
    
    A->>C: Demande données historiques
    C->>A: Transmet données brutes
    
    A->>A: Génère visualisations basiques
    A->>U: Affiche graphiques tendances
    
    U->>A: Demande analyse approfondie
    A->>C: Requête analyse détaillée
    C->>ML: Demande traitement données
    
    ML->>ML: Analyse comportementale
    ML->>ML: Détection anomalies
    ML->>ML: Comparaison cohortes similaires
    
    ML->>C: Résultats d'analyse
    C->>A: Transmet insights
    
    A->>U: Présente analyses avancées
    
    alt Anomalies détectées
        A->>U: Signale points d'attention
        U->>A: Demande détails
        A->>U: Affiche explications et recommandations
    end
    
    U->>A: Demande rapport exportable
    A->>A: Génère document PDF
    A->>U: Propose téléchargement rapport
    
    U->>A: Demande partage avec vétérinaire
    A->>U: Demande coordonnées vétérinaire
    U->>A: Fournit email vétérinaire
    
    A->>C: Demande génération lien sécurisé
    C->>C: Génère URL temporaire avec accès limité
    C->>A: Transmet lien
    
    A->>U: Confirme envoi au vétérinaire
    
    Note over D,ML: Parallèlement, en arrière-plan
    D->>D: Continue collecte données
    D->>C: Synchronisation périodique
    C->>ML: Mise à jour modèle continu
    ML->>C: Amélioration prédictions
```

**Points clés :**

- Visualisation basique immédiate des tendances
- Analyse approfondie via le système ML cloud
- Détection d'anomalies et comparaison avec des profils similaires
- Génération de rapports exportables pour partage
- Option de partage sécurisé avec les vétérinaires
- Processus continu d'amélioration du modèle en arrière-plan

## UC5 : Gestion des alertes

Ce diagramme présente les différents types d'alertes générées par le système et leur traitement.

```mermaid
sequenceDiagram
    participant D as Distributeur
    participant AI as Système IA local
    participant C as Cloud Service
    participant A as Application
    actor U as Utilisateur
    
    alt Alerte niveau bas
        D->>D: Détecte niveau < 20%
        D->>A: Notification niveau bas
        A->>U: Alerte niveau bas croquettes
        U->>A: Confirme réception
        A->>D: Marque alerte comme vue
    end
    
    alt Alerte dysfonctionnement
        D->>D: Détecte blocage mécanique
        D->>D: Tente résolution automatique
        
        alt Résolution échouée
            D->>A: Notification dysfonctionnement urgent
            A->>U: Alerte dysfonctionnement (priorité haute)
            U->>A: Demande diagnostic
            A->>D: Commande auto-diagnostic
            D->>A: Transmet résultats diagnostic
            A->>U: Affiche instructions dépannage
        end
    end
    
    alt Alerte comportementale
        D->>AI: Analyse consommation temps réel
        AI->>AI: Détecte changement significatif
        AI->>D: Signale anomalie comportementale
        D->>C: Demande confirmation anomalie
        C->>C: Vérifie avec modèle global
        
        alt Anomalie confirmée
            C->>D: Confirme anomalie
            D->>A: Notification anomalie comportementale
            A->>U: Alerte changement habitudes
            U->>A: Demande détails
            A->>C: Requête analyse détaillée
            C->>A: Transmet détails et recommandations
            A->>U: Présente analyse et suggestions
            
            U->>A: Demande suivi spécifique
            A->>C: Configure suivi personnalisé
            C->>D: Active monitoring spécifique
        else Fausse alerte
            C->>D: Infirme anomalie
            D->>AI: Ajuste seuils de détection
        end
    end
    
    alt Rappel d'entretien
        D->>D: Vérifie compteur distributions
        D->>D: Détecte besoin nettoyage (>100 distributions)
        D->>A: Notification maintenance préventive
        A->>U: Rappel nettoyage planifié
        
        U->>A: Confirme maintenance effectuée
        A->>D: Réinitialise compteur entretien
    end
    
    alt Perte de connectivité
        D->>D: Détecte absence connexion >30min
        D->>D: Active mode autonome
        
        Note over D: Continue distributions selon dernier planning
        
        D->>D: Restauration connexion
        D->>A: Notification de déconnexion passée
        D->>C: Synchronise données collectées hors-ligne
    end
```

**Points clés :**

- Alertes de niveau bas avec notification utilisateur
- Diagnostic et résolution des dysfonctionnements matériels
- Détection et confirmation des anomalies comportementales
- Rappels de maintenance préventive
- Gestion de la perte de connectivité avec mode autonome

Ces diagrammes de séquence mettent en évidence l'approche holistique du système PET FEEDER, combinant:

- Une intelligence locale pour les opérations critiques
- Une analyse cloud pour les insights avancés
- Une expérience utilisateur fluide et informative
- Un système robuste avec gestion des cas d'erreur
- Une architecture orientée confidentialité des données

L'interaction entre les composants locaux (distributeur, capteurs, IA embarquée) et les services cloud (analyse avancée, apprentissage fédéré) permet d'offrir un service intelligent tout en respectant la vie privée des utilisateurs et en garantissant un fonctionnement fiable même en cas de connectivité limitée.