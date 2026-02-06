#!/usr/bin/env python3
"""
Script de test pour le serveur UDP R-Type
Usage: python3 test_udp_client.py
"""

import socket
import sys
import time

SERVER_HOST = "localhost"
SERVER_PORT = 4242
BUFFER_SIZE = 1024

def test_echo():
    """Test l'echo server"""
    print("🧪 Test 1: Echo Server")
    print("-" * 50)
    
    try:
        # Créer un socket UDP
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.settimeout(2.0)  # Timeout de 2 secondes
        
        # Message à envoyer
        message = "Hello R-Type Server!"
        print(f"📤 Envoi: '{message}'")
        
        # Envoyer le message
        sock.sendto(message.encode(), (SERVER_HOST, SERVER_PORT))
        
        # Recevoir la réponse
        data, server = sock.recvfrom(BUFFER_SIZE)
        response = data.decode()
        
        print(f"📥 Réponse: '{response}'")
        print(f"✅ Test réussi!\n")
        
        sock.close()
        return True
        
    except socket.timeout:
        print("❌ Timeout: Pas de réponse du serveur")
        return False
    except Exception as e:
        print(f"❌ Erreur: {e}")
        return False

def test_multiple_messages():
    """Test l'envoi de plusieurs messages"""
    print("🧪 Test 2: Messages multiples")
    print("-" * 50)
    
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.settimeout(2.0)
        
        messages = ["Message 1", "Message 2", "Message 3"]
        
        for i, msg in enumerate(messages, 1):
            print(f"📤 [{i}] Envoi: '{msg}'")
            sock.sendto(msg.encode(), (SERVER_HOST, SERVER_PORT))
            
            data, _ = sock.recvfrom(BUFFER_SIZE)
            response = data.decode()
            print(f"📥 [{i}] Réponse: '{response}'")
            
            time.sleep(0.1)  # Petit délai entre les messages
        
        print("✅ Test réussi!\n")
        sock.close()
        return True
        
    except Exception as e:
        print(f"❌ Erreur: {e}")
        return False

def test_large_message():
    """Test avec un message plus grand"""
    print("🧪 Test 3: Message de taille moyenne")
    print("-" * 50)
    
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.settimeout(2.0)
        
        # Message de ~500 caractères
        message = "A" * 500
        print(f"📤 Envoi: Message de {len(message)} caractères")
        
        sock.sendto(message.encode(), (SERVER_HOST, SERVER_PORT))
        
        data, _ = sock.recvfrom(BUFFER_SIZE)
        response = data.decode()
        
        print(f"📥 Réponse: {len(response)} caractères reçus")
        
        if "Echo:" in response:
            print("✅ Test réussi!\n")
            sock.close()
            return True
        else:
            print("❌ Réponse inattendue")
            return False
        
    except Exception as e:
        print(f"❌ Erreur: {e}")
        return False

def main():
    print("=" * 50)
    print("  TEST CLIENT UDP - R-TYPE SERVER")
    print("=" * 50)
    print(f"Serveur: {SERVER_HOST}:{SERVER_PORT}\n")
    
    # Vérifier que le serveur est accessible
    print("🔍 Vérification de la connexion au serveur...")
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.settimeout(1.0)
        sock.sendto(b"ping", (SERVER_HOST, SERVER_PORT))
        sock.recvfrom(BUFFER_SIZE)
        print("✅ Serveur accessible\n")
        sock.close()
    except:
        print("❌ Serveur non accessible!")
        print("   Assurez-vous que le serveur est lancé avec:")
        print("   ./build/build/Release/bin/server\n")
        sys.exit(1)
    
    # Exécuter les tests
    results = []
    results.append(test_echo())
    results.append(test_multiple_messages())
    results.append(test_large_message())
    
    # Résumé
    print("=" * 50)
    print("  RÉSUMÉ DES TESTS")
    print("=" * 50)
    passed = sum(results)
    total = len(results)
    print(f"Tests réussis: {passed}/{total}")
    
    if passed == total:
        print("🎉 Tous les tests sont passés!")
        sys.exit(0)
    else:
        print("⚠️  Certains tests ont échoué")
        sys.exit(1)

if __name__ == "__main__":
    main()
