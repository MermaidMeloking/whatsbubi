from socket import socket, AF_INET, SOCK_STREAM, SOL_SOCKET, SO_REUSEADDR
from threading import Thread, Lock


def log(inputText):
    with open("serverLog.txt", "a") as f:
        f.write(f"{inputText}\n")


class Client:
    clients = {}                 # attributo di classe: mappa username -> socket
    clients_lock = Lock()
    loggedUser = 0

    def __init__(self, clientSocket):
        with Client.clients_lock:
            Client.loggedUser += 1
            n = Client.loggedUser
        self._clientSocket = clientSocket
        self._username = None                       # esiste PRIMA di chiamare il setter
        self.setUsername(f"unlogged{n}")            # nome auto-generato, sempre valido

    # --- getter/setter (metodi normali, restituiscono codici) ---
    def getUsername(self):
        return self._username

    def setUsername(self, newUser):
        if newUser == "":
            return 401                              # username vuota
        with Client.clients_lock:
            if newUser in Client.clients:
                return 401                          # già in uso
            old_username = self._username
            Client.clients[newUser] = self._clientSocket
            if old_username in Client.clients:
                del Client.clients[old_username]
            self._username = newUser
        return 200                                  # successo

    # --- comandi (metodi di istanza) ---
    def message(self, message):
        if message == "":
            return 502
        print(f"{self._username}: {message}")
        return 200

    def sockSend(self, msg):
        self._clientSocket.send(f"{msg}".encode())
        log(f"inviato {msg} a {self._username}")

    def sockRcv(self, msg):
        parsed = msg.split(";")
        cmd = parsed[0].strip().lower()
        args = parsed[1:]

        if cmd == "setuser":
            return self.setUsername(args[0] if args else "")
        if cmd == "message":
            return self.message(args[0] if args else "")
        if cmd == "quit":
            return 1
        if cmd == "list":
            return 2
        return 0

    def close(self):
        try:
            self.sockSend("chiudo")                 # tenta il saluto
        except OSError:
            pass                                    # socket già morta: ignora
        with Client.clients_lock:
            Client.clients.pop(self._username, None)
        self._clientSocket.close()
        log(f"connessione chiusa con {self._username}")

    @staticmethod
    def onlineClients():
        with Client.clients_lock:
            out = f"Client connessi: {len(Client.clients)}\n"
            for username, c in Client.clients.items():
                out += f"      {username} - {c.getpeername()}\n"
        return out



   


def log(inputText):
    with open("serverLog.txt", "a") as f:
        f.write(f"{inputText}\n")




def main():
  
    serverSocket = socket(AF_INET, SOCK_STREAM)         # welcoming socket
    serverSocket.setsockopt(SOL_SOCKET, SO_REUSEADDR, 1)   # ← QUI, prima del bind
    serverSocket.bind(('', 12001))
    serverSocket.listen(1)
    try:
        while True:
            connectionSocket, addr = serverSocket.accept()
            Thread(target=clientHandler, args=(connectionSocket, addr)).start()
    except (KeyboardInterrupt,EOFError):            # premi Ctrl+C
        print("\nChiusura del server...")
    finally:
        serverSocket.close()             # ← eseguito SEMPRE: libera la porta
        log("Porta liberata, server terminato.")

def clientHandler(connectionSocket, addr):
    #CREO OGGETTO
    client = Client(connectionSocket) 
    firstMSG = connectionSocket.recv(1024).decode()
    while firstMSG.split(";")[0].strip().lower() != "setuser":
        client.sockSend("Prima di procedere esegui: setuser;<username>")
        firstMSG = connectionSocket.recv(1024).decode()
    statusReceive = client.sockRcv(firstMSG)
    client.sockSend(statusReceive)
    if statusReceive == 401:
        client.close()
        return
    # --- MENU: loop dei messaggi ---
    try:
        while True:
            msg = connectionSocket.recv(1024).decode()
            statusReceive = client.sockRcv(msg)
            if statusReceive == 1:
                break
            elif statusReceive == 2:
                client.sockSend(Client.onlineClients())
            else:
                client.sockSend("messaggio ricevuto")
    finally:
        client.close()                    # UNA riga: saluta + rimuove + chiude + logga

def log(inputText):
    with open("serverLog.txt", "a") as f:
        f.write(f"{inputText}\n")



if __name__ == "__main__":
    main()