# Topics MQTT

## Topics publiés par le device (à surveiller)

### Topics principaux :

1. **`petfeeder/{device_id}/status`**
    - Publié toutes les 30 secondes
    - Contient : état online/offline, uptime, WiFi RSSI, statistiques de nourrissage, configuration

2. **`petfeeder/{device_id}/feeding`**
    - Publié à chaque nourrissage
    - Contient : type (manual/auto/scheduled/remote), amount, timestamp, total

3. **`petfeeder/{device_id}/alert`**
    - Alertes et notifications
    - Types : info, warning, error

4. **`petfeeder/{device_id}/auth`**
    - Événements d'authentification et sécurité
    - Utile pour le monitoring de sécurité

### Topics des commandes (version 07) :

5. **`petfeeder/{device_id}/command/ack`**
    - Accusés de réception des commandes

6. **`petfeeder/{device_id}/command/result`**
    - Résultats d'exécution des commandes

7. **`petfeeder/{device_id}/lwt`** (Last Will and Testament)
    - Indique si le device est offline de manière inattendue

## Topics pour envoyer des commandes

1. **`petfeeder/{device_id}/command`**
    - Commandes disponibles : `dispense`, `set_schedule`, `get_schedule`, `delete_schedule`, `adjust_serving`, `firmware_update`, `reboot`, `buzz`, `status`

2. **`petfeeder/{device_id}/config`**
    - Modification de la configuration (ex: servingTime)

3. **`petfeeder/{device_id}/cert_update`**
    - Mise à jour des certificats (avancé)

## Pour trouver votre device_id :

Le `device_id` est généré automatiquement depuis l'adresse MAC de votre ESP32. Il s'affiche dans le Serial Monitor au démarrage, par exemple : `A1B2C3D4E5F6`

**Exemple de topic complet** : `petfeeder/A1B2C3D4E5F6/status`

## Tip pour surveiller tous les topics :

Dans MQTT Explorer ou votre client MQTT, abonnez-vous à :
```
petfeeder/#
```
