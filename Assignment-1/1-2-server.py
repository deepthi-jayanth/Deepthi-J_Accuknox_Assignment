from flask import Flask, jsonify, request, send_file
import matplotlib.pyplot as plt
app = Flask(__name__)
scores=[
    {"id": 1, "name": "Deepthi", "score": 85},
    {"id": 2, "name": "Sarvesh", "score": 92},
    {"id": 3, "name": "Yaswanth", "score": 76},
    {"id": 4, "name": "Bhuvana", "score": 88},
    {"id": 5, "name": "Jayanth", "score": 79},
    {"id": 6, "name": "Arun", "score": 95},
    {"id": 7, "name": "Preeti", "score": 68},
    {"id": 8, "name": "Pavi", "score": 91},
    {"id": 9, "name": "Nethra", "score": 73},
    {"id": 10, "name": "Meena", "score": 84},
    {"id": 11, "name": "Akshatha", "score": 89},
    {"id": 12, "name": "Nikitha", "score": 97},
    {"id": 13, "name": "Surya", "score": 62},
    {"id": 14, "name": "Mohith", "score": 81},
    {"id": 15, "name": "Seshan", "score": 78},
    {"id": 16, "name": "Kirthi", "score": 93},
    {"id": 17, "name": "Harshitha", "score": 70},
    {"id": 18, "name": "Roshni", "score": 86},
    {"id": 19, "name": "Tanvi", "score": 75},
    {"id": 20, "name": "Aishwarya", "score": 90},
    {"id": 21, "name": "Soundarya", "score": 66},
    {"id": 22, "name": "Suvetha", "score": 99},
    {"id": 23, "name": "Jahnvi", "score": 82},
    {"id": 24, "name": "Deepa", "score": 87},
    {"id": 25, "name": "Kirthi", "score": 71},
    {"id": 26, "name": "Anku", "score": 94},
    {"id": 27, "name": "Mighty", "score": 80},
    {"id": 28, "name": "Raju", "score": 77},
    {"id": 29, "name": "Adwaith", "score": 83},
    {"id": 30, "name": "Sukesh", "score": 96}
]



@app.route('/scores', methods=['GET'])
def retrieve_scores():
    return jsonify(scores)

@app.route('/visualise', methods=['GET'])
def visualise_data():
    names = []
    marks = []
    for student in scores:
        names.append(student['name'])
        marks.append(student['score'])
    plt.bar(names, marks)
    plt.xlabel('Students')
    plt.ylabel('Scores')
    plt.title('Students Test Scores')
    plt.xticks(rotation=45)
    plt.tight_layout()
    plt.savefig('barchart.png')
    plt.close()
    return send_file('barchart.png', mimetype='image/png')

if __name__ == '__main__':
    app.run(debug=True)