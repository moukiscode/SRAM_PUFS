import chipwhisperer as cw
import subprocess
import sys
import numpy as np
import matplotlib.pyplot as plt
import csv
import random
import time

##########################################################################################################################################
subprocess.run(["make", "PLATFORM=CW308_STM32F3"], check=True)
##########################################################################################################################################
scope = cw.scope()
target = cw.target(scope)
scope.default_setup()

##########################################################################################################################################
prog = cw.programmers.STM32FProgrammer
cw.program_target(scope, prog, "puf_sram-CW308_STM32F3.hex")

##########################################################################################################################################

## TODO : Écrivez ici le programme pour récupérer les données.
## Choisissez la quantité de données que vous souhaitez extraire de la SRAM


print("INFO : uC power cycle in progress")
scope.io.target_pwr = False
time.sleep(1)
scope.io.target_pwr = True
time.sleep(1)
target.flush()
print("INFO : uC power cycle complete")

print("Plain Text Authentification")
print("Manual or automatic mode (manual/auto)?")
cmd = input(">>> ")

if(cmd == "m" or cmd == "manual"):
    print("Card number to test for")
    keyNumber = input(">>> ")
    cardFilePath = f"computedData/key_{keyNumber}.csv"
    with open(cardFilePath) as f:
        key = [int(col) for row in csv.reader(f) for col in row]

    candidates = [(B, b) for B in range(8) for b in range(8) if key[B*8 + b] != -1]
    query = random.sample(candidates, 16)
    queryBytes = bytes((byte << 4) | bit for byte, bit in query)
    print(f"Query ({len(queryBytes)} bytes) : {queryBytes}")
    target.simpleserial_write('a', queryBytes)
    response = target.simpleserial_read('w', 2, timeout = 1000)
    print(f"Target response : {response[0]*256+response[1]}")
    expected_response = 0
    for k in range(16):
        if(int(key[(query[k][0]*8)+query[k][1]]) != -1):
            expected_response = expected_response + (int(key[(query[k][0]*8)+query[k][1]])*(2**(15-k)))
    print(f"Expected : {expected_response}")
    if(int.from_bytes(response) == expected_response):
        print("Nominal response sent by the uC. Authentification passed.")
    else :
        print("Abnormal response sent by the uC. Authentification failed.")
elif(cmd == "a" or cmd == "auto"):
    print(f"Automatic mode not yet implemented")
else:
    print(f"'{cmd}' is not a command")


#target.simpleserial_write('a', octets_num)


##########################################################################################################################################
try:
    scope.dis()
except Exception:
    pass

print("Déconnexion réussie.")
