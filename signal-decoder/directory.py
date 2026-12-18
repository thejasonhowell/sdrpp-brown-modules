import csv,json,sqlite3,re
db=sqlite3.connect('dmr-directory.sqlite')
db.executescript('create table radios(id integer primary key,name text); create table groupset(id integer primary key,name text);')
with open('users.csv',encoding='utf-8-sig',errors='replace') as f:
 db.executemany('insert or replace into radios values (?,?)',((r[0],r[1].strip()) for r in csv.reader(f) if len(r)>1 and r[0].isdigit() and re.fullmatch('[A-Za-z0-9/-]{2,16}',r[1].strip())))
g=json.load(open('groups.json'))
g.update({'311752':'CI-Local','31171':'Illinois Link','9':'Local'})
db.executemany('insert into groupset values (?,?)',[(int(k),' '.join(v.split())[:72]) for k,v in g.items() if k.isdigit() and v])
db.commit()
print(db.execute('select count(*) from radios').fetchone(),db.execute('select count(*) from groupset').fetchone())
