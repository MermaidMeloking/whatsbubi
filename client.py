from socket import socket, AF_INET, SOCK_STREAM


def main():
    clientSocket = socket(AF_INET, SOCK_STREAM)
    clientSocket.connect(('127.0.0.1', 12001))          # 3-way handshake
    log("connesssione riuscita")
    try:
        username=input("inserisci una username: ")
        status=sndUsername(clientSocket,username)
        while(True):
            sentence = input('Input: ')
            status=sndMsg(clientSocket,sentence)
            if(status==1):
                break;
    except (KeyboardInterrupt,EOFError):            # premi Ctrl+C
        print("\nChiusura della connessione...")
    finally:
        clientSocket.close()
        log("connessione terminata")

def sndUsername(clientSocket,user):
        mess=f"setuser;{user}"
        clientSocket.send(mess.encode())                # niente indirizzo: la connessione lega i due estremi
        resp=clientSocket.recv(1024).decode()
        if(resp.strip()=="200"):
            return 0
        else:
            return 1
        
def sndMsg(clientSocket,msg):
    clientSocket.send(msg.encode())                # niente indirizzo: la connessione lega i due estremi

    resp=clientSocket.recv(1024).decode()
    if(resp.strip()=="chiudo"):
        return 1
    print(f"From Server:\n{resp}")
    return 0

def log(inputText):
    with open("clientLog.txt", "a") as f:
        f.write(f"{inputText}\n")

def genera_id(n=5):
    return ''.join(random.choices(string.ascii_letters + string.digits, k=n))

if __name__ == "__main__":
    main()