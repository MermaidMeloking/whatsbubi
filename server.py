from socket import socket, AF_INET, SOCK_STREAM, SOL_SOCKET, SO_REUSEADDR
from threading import Thread, Lock
clients = {}
clients_lock = Lock()      # il lucchetto che protegge la lista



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
    username=""
    while True:
        firstMSG = connectionSocket.recv(1024).decode()

        while firstMSG.split(";")[0].strip().lower() != "setuser":
            sockSend(
                "Prima di procedere esegui il comando setuser seguito dalla tua username\n",
                connectionSocket,
                addr
            )

            firstMSG = connectionSocket.recv(1024).decode()

        statusReceive = sockRcv(firstMSG, connectionSocket)

        if statusReceive == 501:
            serverErrorHandler(501)
            connectionSocket.close()
            return
        else:
            username = statusReceive
            sockSend(200,connectionSocket,addr)

        break

    try:
        while True:
            statusReceive = sockRcv(
                connectionSocket.recv(1024).decode(),username,
                connectionSocket
            )

            if statusReceive == 1:
                break

            elif statusReceive == 2:
                sockSend(onlineClients(), connectionSocket, addr)

            else:
                sockSend("messaggio ricevuto", connectionSocket, addr)

    finally:
        with clients_lock:
            del clients[username]

    sockSend("chiudo", connectionSocket, addr)
    connectionSocket.close()
    log(f"connessione chiusa con {addr}")


def onlineClients():
    with clients_lock:
        out=f"Client connessi: {len(clients)}\n"
        for username, c in clients.items():
            out+=f"      {username} - {c.getpeername()}\n"
    return out

def sockRcv(msg, *args):
    parsedString = msg.split(";")

    if len(args) == 1:
        clientSocket = args[0]
        username = None

    elif len(args) == 2:
        username = args[0]
        clientSocket = args[1]

    else:
        return 0

    if len(parsedString) > 1:
        if parsedString[0] in comandi:
            arguments = parsedString[1:]
            if(username!=None):
                return comandi[parsedString[0]](
                    clientSocket,
                    username,
                    arguments
                )
            else:
                    return comandi[parsedString[0]](
                    clientSocket,
                    arguments
                )

    if parsedString[0].strip().lower() == "quit":
        return 1

    if parsedString[0].strip().lower() == "list":
        return 2

    return 0

def setUser(connectionSocket, *args):

    if len(args) == 1:
        username = args[0]

        if username[0] == "":
            return ["error", 501]

        with clients_lock:
            clients[username[0]] = connectionSocket

        return username[0]

    elif len(args) == 2:
        oldusername = args[0]
        username = args[1]

        if username[0] == "":
            return ["error", 501]

        with clients_lock:
            del clients[oldusername]
            clients[username[0]] = connectionSocket

        return username[0]

def message(connectionSocket,username, args):

    msg = args[0]

    if msg == "":
        return ["error", 502]

    print(f"{username}: {msg}")
    return 200



def sockSend(msg,connectionSocket,addr):
    connectionSocket.send(f"{msg}".encode())
    log(f"inviato {msg} to {addr}")

def log(inputText):
    with open("serverLog.txt", "a") as f:
        f.write(f"{inputText}\n")

comandi = {
    "message": message,
    "setuser": setUser
}

if __name__ == "__main__":
    main()