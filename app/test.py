# import requests
# # https://cn-jz3k.onrender.com
# print(requests.get("https://cn-jz3k.onrender.com/experiment/19?view=true").text)
import requests
print(requests.get(f"https://cn-jz3k.onrender.com/experiment/{int(input('Exp no: '))}?view=true").text)