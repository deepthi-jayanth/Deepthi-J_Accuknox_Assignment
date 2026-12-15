
import requests, sqlite3, csv

conn = sqlite3.connect('users.db')
c = conn.cursor()
c.execute('CREATE TABLE IF NOT EXISTS users (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT, email TEXT)')

with open('name-email.csv', 'r') as file:
    out = csv.DictReader(file)
    for i in out:
        c.execute('INSERT INTO users (name, email) VALUES (?, ?)', (i['name'], i['email']))
conn.commit()

c.execute('SELECT * FROM users')
users = c.fetchall() 
for user in users:
    print(user)