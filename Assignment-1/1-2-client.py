import requests
from PIL import Image
url='http://127.0.0.1:5000/scores'
response=requests.get(url)
scores = response.json()

def calculate_average(scores):
    sum=0
    avg=0
    for student in scores:
        sum=sum+student['score']
    avg=sum/len(scores)
    return avg
print("Scores fetched from dataset API:")
for student in scores:
    print(f"Name: {student['name']}, Score: {student['score']}")
average = calculate_average(scores)
print(f"Average Score: {average}")

url1 = 'http://127.0.0.1:5000/visualise'

response1 = requests.get(url1)
with open('barchart.png', 'wb') as file:
    file.write(response1.content)

img = Image.open('barchart.png')
img.show()

print("Here is the barchart!")   
