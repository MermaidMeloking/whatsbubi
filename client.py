from socket import socket, AF_INET, SOCK_STREAM

def main():
    #connessione al socket
    clientSocket = socket(AF_INET,SOCK_STREAM)
    clientSocket.connect(('127.0.0.1',12001))
    log("Connessione Riuscita")
    print("...Connected....")
    try:
        sndUsername(clientSocket)
        while(True):

            mode = menu()
            while(True):
                try:
                    status=funzionalita[mode](clientSocket)
                    if(status in [200,298]):
                        log(f"status:{status}")
                    elif(status==299):
                        log(f"status:{status}")
                        break
                    else:
                        log(f"ERROR status:{status}")
                except(KeyboardInterrupt,EOFError):
                    print(f"\nTorno al menù...")
                    break
 
    except(KeyboardInterrupt,EOFError):
        print(f"\nChiusura della connessione")

    finally:
        clientSocket.close()
        log("Connessione terminata")

    #selezione menu funzionalita

def menu():
    print("Benvenuto\nSeleziona una delle seguenti modalità:")
    for elem in funzionalita.keys():
        print(elem)
    while True:
        sel = input(">: ")
        if sel in funzionalita:        # 'in dict' controlla le chiavi
            return sel                 # valido → esci e restituisci
        print("non valida")


def sndUsername(clientSocket):
        username=input("inserisci la tua username >: ")
        print(username)
        mess=f"setuser;{username}"
        print(mess)
        clientSocket.send(mess.encode())                # niente indirizzo: la connessione lega i due estremi
        resp=clientSocket.recv(1024).decode()
        print(resp)
        
def sndMsg(clientSocket):
    
    msg="message;"+input("inserisci il messaggio >: ")
    clientSocket.send(msg.encode())                # niente indirizzo: la connessione lega i due estremi
    resp=clientSocket.recv(1024).decode()
    if(resp.strip()=="chiudo"):
        return 299
    print(f"From Server:\n{resp}")
    return 200

def onlineList(clientSocket):
    clientSocket.send("list".encode())
    resp=clientSocket.recv(1024).decode()
    print(resp)
    return 299
    

def log(inputText):
    with open("clientLog.txt", "a") as f:
        f.write(f"{inputText}\n")
    return 200

funzionalita={
    "setUser":sndUsername,
    "sendMessage":sndMsg,
    "onlineList":onlineList,
    "quit":quit
}

if __name__ == "__main__":
    main()


