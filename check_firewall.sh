#!/bin/bash
# Script pour vérifier et configurer le firewall pour le port UDP 4242

echo "=== Vérification du firewall pour le port UDP 4242 ==="
echo ""

# Vérifier si le port est ouvert
echo "1. Vérification des règles iptables:"
sudo iptables -L INPUT -n -v | grep 4242 || echo "   Aucune règle trouvée pour le port 4242"

echo ""
echo "2. Vérification avec netstat/ss:"
sudo netstat -tulpn 2>/dev/null | grep 4242 || sudo ss -tulpn 2>/dev/null | grep 4242 || echo "   Le serveur n'est pas en cours d'exécution"

echo ""
echo "3. Pour ouvrir le port UDP 4242 avec iptables:"
echo "   sudo iptables -A INPUT -p udp --dport 4242 -j ACCEPT"
echo "   sudo iptables-save"

echo ""
echo "4. Pour ouvrir le port avec firewalld (si installé):"
echo "   sudo firewall-cmd --permanent --add-port=4242/udp"
echo "   sudo firewall-cmd --reload"

echo ""
echo "5. Pour ouvrir le port avec ufw (si installé):"
echo "   sudo ufw allow 4242/udp"

