
import requests, sqlite3

conn = sqlite3.connect('books.db')
c = conn.cursor()
c.execute('CREATE TABLE IF NOT EXISTS books (id INTEGER PRIMARY KEY AUTOINCREMENT, title TEXT, author_key TEXT, author TEXT, publication_year INTEGER)')

url="https://openlibrary.org/search.json?q=the+lord+of+the+rings"
response=requests.get(url)
# print(response.json())

data = response.json()
for i in range(len(data['docs'])):
    title = data['docs'][i].get('title', 'Unknown')
    author = data['docs'][i].get('author_name','Unknown')[0]
    author_key = data['docs'][i].get('author_key','Unknown')[0]
    publication_year = data['docs'][i].get('first_publish_year', None)
    c.execute('INSERT INTO books (title, author_key, author, publication_year) VALUES (?, ?, ?, ?)', (title, author_key, author, publication_year))
conn.commit()

c.execute('SELECT * FROM books')
rows = c.fetchall()
for row in rows:
    print(row)



