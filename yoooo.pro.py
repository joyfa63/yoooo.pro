"""Campus Transport Information Portal (FR1-FR17)
Run:  pip install flask   then   python app.py   then open http://127.0.0.1:5000
"""
import secrets, sqlite3, time
from datetime import date
from flask import Flask, g, session, request, redirect, abort, flash, render_template_string
from werkzeug.security import generate_password_hash, check_password_hash

app = Flask(__name__)
app.secret_key = secrets.token_hex(32)
DB = "transport.db"
ROLES = ("admin", "driver", "passenger")

SCHEMA = """
CREATE TABLE IF NOT EXISTS attempts(name TEXT PRIMARY KEY, count INTEGER, until REAL);
CREATE TABLE IF NOT EXISTS users(id INTEGER PRIMARY KEY, name TEXT UNIQUE, password TEXT, role TEXT, active INTEGER DEFAULT 1);
CREATE TABLE IF NOT EXISTS routes(id INTEGER PRIMARY KEY, origin TEXT, destination TEXT, stops TEXT);
CREATE TABLE IF NOT EXISTS buses(id INTEGER PRIMARY KEY, plate TEXT UNIQUE, seats INTEGER, active INTEGER DEFAULT 1);
CREATE TABLE IF NOT EXISTS trips(id INTEGER PRIMARY KEY, route_id INTEGER, bus_id INTEGER, driver_id INTEGER, date TEXT, time TEXT, status TEXT DEFAULT 'scheduled');
CREATE TABLE IF NOT EXISTS requests(id INTEGER PRIMARY KEY, user_id INTEGER, detail TEXT, status TEXT DEFAULT 'pending');
CREATE TABLE IF NOT EXISTS faults(id INTEGER PRIMARY KEY, bus_id INTEGER, detail TEXT, date TEXT);
CREATE TABLE IF NOT EXISTS feedback(id INTEGER PRIMARY KEY, user_id INTEGER, detail TEXT, reply TEXT DEFAULT '', status TEXT DEFAULT 'new', date TEXT);
CREATE TABLE IF NOT EXISTS posts(id INTEGER PRIMARY KEY, detail TEXT);
CREATE TABLE IF NOT EXISTS notes(id INTEGER PRIMARY KEY, target TEXT, detail TEXT);
"""

def db():
    if "db" not in g:
        g.db = sqlite3.connect(DB)
        g.db.row_factory = sqlite3.Row
    return g.db

@app.teardown_appcontext
def close(_):
    if "db" in g:
        g.db.close()

def q(sql, *args):
    return db().execute(sql, args).fetchall()

def run(sql, *args):
    db().execute(sql, args)
    db().commit()

def setup():
    with sqlite3.connect(DB) as con:
        con.executescript(SCHEMA)
        if not con.execute("SELECT 1 FROM users").fetchone():
            for name, role in (("admin", "admin"), ("driver", "driver"), ("user", "passenger")):
                con.execute("INSERT INTO users(name,password,role) VALUES(?,?,?)",
                            (name, generate_password_hash("pass123"), role))

# FR1: login, permissions and form protection
def me():
    rows = q("SELECT * FROM users WHERE id=? AND active=1", session.get("uid"))
    return rows[0] if rows else None

@app.before_request
def csrf():
    session.setdefault("token", secrets.token_hex(16))
    if request.method == "POST" and request.form.get("token") != session["token"]:
        abort(400)

PAGES = {
    "password": ROLES, "schedules": ROLES, "notices": ROLES, "routes": ("admin",), "buses": ("admin",),
    "users": ("admin",), "reports": ("admin",), "announcements": ("admin",),
    "trips": ("driver",), "faults": ("driver",),
    "requests": ("admin", "passenger"), "feedback": ("admin", "passenger"),
}

# action name -> roles allowed to perform it
ACTIONS = {
    "password": "admin driver passenger",
    "add_route": "admin", "edit_route": "admin", "delete_route": "admin",
    "add_trip": "admin", "edit_trip": "admin", "add_bus": "admin", "edit_bus": "admin",
    "add_user": "admin", "edit_user": "admin", "toggle": "admin", "decide": "admin",
    "reply": "admin", "post": "admin", "edit_post": "admin", "send": "admin",
    "status": "admin driver", "fault": "driver", "ask": "passenger", "feedback": "passenger",
}

def booked(d, t, bus, driver, skip=0):
    return q("SELECT 1 FROM trips WHERE date=? AND time=? AND status!='cancelled' AND id!=? AND (bus_id=? OR driver_id=?)",
             d, t, skip, bus, driver)

def notify(target, text):
    run("INSERT INTO notes(target,detail) VALUES(?,?)", str(target), text)

@app.post("/do/<action>")
def do(action):
    user, f = me(), request.form
    if not user or user["role"] not in ACTIONS.get(action, "").split():
        abort(403)
    today = date.today().isoformat()
    if action == "password":
        if not check_password_hash(user["password"], f["current"]):
            flash("Current password is wrong.")
        elif len(f["new"]) < 8 or f["new"] != f["confirm"]:
            flash("New password needs 8+ characters and both entries must match.")
        else:
            run("UPDATE users SET password=? WHERE id=?", generate_password_hash(f["new"]), user["id"])
            flash("Password changed.")
    elif action == "add_route":        # FR4
        run("INSERT INTO routes(origin,destination,stops) VALUES(?,?,?)", f["origin"], f["destination"], f["stops"])
    elif action == "edit_route":
        run("UPDATE routes SET origin=?,destination=?,stops=? WHERE id=?", f["origin"], f["destination"], f["stops"], f["id"])
    elif action == "delete_route":
        if q("SELECT 1 FROM trips WHERE route_id=?", f["id"]):
            flash("This route has trips, so it cannot be deleted.")
        else:
            run("DELETE FROM routes WHERE id=?", f["id"])
    elif action == "add_trip":         # FR5, FR10
        if booked(f["date"], f["time"], f["bus"], f["driver"]):
            flash("That bus or driver is already booked at this time.")
        else:
            run("INSERT INTO trips(route_id,bus_id,driver_id,date,time) VALUES(?,?,?,?,?)",
                f["route"], f["bus"], f["driver"], f["date"], f["time"])
    elif action == "edit_trip":
        trip = q("SELECT * FROM trips WHERE id=?", f["id"])[0]
        if booked(f["date"], f["time"], trip["bus_id"], trip["driver_id"], trip["id"]):
            flash("That bus or driver is already booked at this time.")
        else:
            run("UPDATE trips SET date=?,time=? WHERE id=?", f["date"], f["time"], f["id"])
    elif action == "status":           # FR7
        if f["status"] not in ("started", "delayed", "completed", "cancelled"):
            abort(400)
        if user["role"] == "driver" and not q("SELECT 1 FROM trips WHERE id=? AND driver_id=?", f["id"], user["id"]):
            abort(403)
        run("UPDATE trips SET status=? WHERE id=?", f["status"], f["id"])
    elif action == "fault":            # FR8
        run("INSERT INTO faults(bus_id,detail,date) VALUES(?,?,?)", f["bus"], f["detail"], today)
        notify("admin", "Bus fault: " + f["detail"])
        flash("Fault reported.")
    elif action in ("add_bus", "edit_bus"):   # FR9
        try:
            if action == "add_bus":
                run("INSERT INTO buses(plate,seats) VALUES(?,?)", f["plate"], f["seats"])
            else:
                run("UPDATE buses SET plate=?,seats=? WHERE id=?", f["plate"], f["seats"], f["id"])
        except sqlite3.IntegrityError:
            flash("That plate number already exists.")
    elif action in ("add_user", "edit_user"): # FR11
        if f["role"] not in ROLES:
            abort(400)
        if action == "edit_user":
            run("UPDATE users SET role=? WHERE id=? AND id!=?", f["role"], f["id"], user["id"])
        elif q("SELECT 1 FROM users WHERE name=?", f["name"]):
            flash("Name already taken.")
        else:
            run("INSERT INTO users(name,password,role) VALUES(?,?,?)",
                f["name"], generate_password_hash(f["password"]), f["role"])
    elif action == "toggle":
        if f["table"] not in ("users", "buses"):
            abort(400)
        if not (f["table"] == "users" and f["id"] == str(user["id"])):
            run(f"UPDATE {f['table']} SET active=1-active WHERE id=?", f["id"])
    elif action == "ask":
        run("INSERT INTO requests(user_id,detail) VALUES(?,?)", user["id"], f["detail"])
    elif action == "decide":           # FR12
        if f["status"] not in ("approved", "rejected"):
            abort(400)
        req = q("SELECT * FROM requests WHERE id=?", f["id"])[0]
        run("UPDATE requests SET status=? WHERE id=?", f["status"], f["id"])
        notify(req["user_id"], f"Your request was {f['status']}: {req['detail']}")
    elif action == "feedback":         # FR13
        run("INSERT INTO feedback(user_id,detail,date) VALUES(?,?,?)", user["id"], f["detail"], today)
    elif action == "reply":            # FR14
        run("UPDATE feedback SET reply=?,status=? WHERE id=?", f["reply"], f["status"], f["id"])
    elif action == "post":             # FR16
        run("INSERT INTO posts(detail) VALUES(?)", f["detail"])
    elif action == "edit_post":
        run("UPDATE posts SET detail=? WHERE id=?", f["detail"], f["id"])
    elif action == "send":             # FR17
        if f["target"] not in ("all",) + ROLES:
            abort(400)
        notify(f["target"], q("SELECT detail FROM posts WHERE id=?", f["id"])[0]["detail"])
        flash("Announcement sent.")
    return redirect(request.referrer or "/")

@app.route("/", methods=["GET", "POST"])
def login():
    if request.method == "POST":
        name = request.form["name"]
        tried = q("SELECT * FROM attempts WHERE name=?", name)
        if tried and tried[0]["until"] > time.time():
            flash("Too many attempts. Try again in 15 minutes.")
        else:
            rows = q("SELECT * FROM users WHERE name=? AND active=1", name)
            if rows and check_password_hash(rows[0]["password"], request.form["password"]):
                run("DELETE FROM attempts WHERE name=?", name)
                session["uid"] = rows[0]["id"]
                return redirect("/schedules")
            # 5 wrong tries lock the name for 15 minutes
            count = tried[0]["count"] + 1 if tried and not tried[0]["until"] else 1
            until = time.time() + 900 if count >= 5 else 0
            run("INSERT OR REPLACE INTO attempts VALUES(?,?,?)", name, count, until)
            flash("Wrong name or password.")
    return render_template_string(HTML, page="login", user=None, pages=[], data={}, token=session["token"])

@app.post("/logout")
def logout():
    session.clear()
    return redirect("/")

TRIPS = """SELECT t.*, r.origin, r.destination, r.stops, b.plate, u.name AS driver FROM trips t
JOIN routes r ON r.id=t.route_id JOIN buses b ON b.id=t.bus_id JOIN users u ON u.id=t.driver_id"""

@app.get("/<page>")
def show(page):
    user = me()
    if not user:
        return redirect("/")
    if user["role"] not in PAGES.get(page, ()):
        abort(403)
    a, uid, data = request.args, user["id"], {}
    admin = user["role"] == "admin"
    if page == "schedules":            # FR2, FR3
        like = f"%{a.get('search', '')}%"
        day = a.get("day", "")
        data["trips"] = q(TRIPS + " WHERE (r.origin LIKE ? OR r.destination LIKE ? OR r.stops LIKE ?) AND (?='' OR t.date=?) ORDER BY t.date,t.time",
                          like, like, like, day, day)
        data["routes"] = q("SELECT * FROM routes")
        data["buses"] = q("SELECT * FROM buses WHERE active=1")
        data["drivers"] = q("SELECT * FROM users WHERE role='driver' AND active=1")
    elif page == "trips":              # FR6
        data["trips"] = q(TRIPS + " WHERE t.driver_id=? ORDER BY t.date,t.time", uid)
    elif page in ("routes", "buses", "users", "posts"):
        data["rows"] = q(f"SELECT * FROM {page}")
    elif page == "faults":
        data["buses"] = q("SELECT * FROM buses")
    elif page in ("requests", "feedback"):
        data["rows"] = q(f"SELECT x.*, u.name FROM {page} x JOIN users u ON u.id=x.user_id WHERE ? OR x.user_id=?", admin, uid)
    elif page == "announcements":
        data["rows"] = q("SELECT * FROM posts")
    elif page == "notices":
        data["rows"] = q("SELECT detail FROM notes WHERE target IN ('all',?,?) UNION ALL SELECT detail FROM posts", user["role"], str(uid))
    elif page == "reports" and a.get("start"):  # FR15
        period = (a["start"], a["end"])
        for label, table in (("Trips", "trips"), ("Faults", "faults"), ("Feedback", "feedback")):
            data[label] = q(f"SELECT COUNT(*) AS n FROM {table} WHERE date BETWEEN ? AND ?", *period)[0]["n"]
        data["Buses used"] = q("SELECT COUNT(DISTINCT bus_id) AS n FROM trips WHERE date BETWEEN ? AND ?", *period)[0]["n"]
    pages = [p for p, roles in PAGES.items() if user["role"] in roles]
    return render_template_string(HTML, page=page, user=user, pages=pages, data=data, token=session["token"])

HTML = """
<!doctype html><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Campus Transport Information Portal</title>
<style>
body{font:16px system-ui;max-width:760px;margin:auto;padding:12px}
h1{background:#f2b705;color:#14232e;padding:10px;font-size:1.3rem}
input,select,button{font:inherit;padding:6px;margin:2px}
.row{border-left:4px solid #f2b705;padding:6px 10px;margin:8px 0}
nav a{margin-right:10px}
</style>
{% macro start(action, id='') %}<form method="post" action="/do/{{action}}">
<input type="hidden" name="token" value="{{token}}"><input type="hidden" name="id" value="{{id}}">{% endmacro %}
{% macro inp(name, value='', type='text') %}<input name="{{name}}" type="{{type}}" value="{{value}}" placeholder="{{name}}" aria-label="{{name}}" required>{% endmacro %}
{% macro pick(name, rows, label) %}<select name="{{name}}" required>{% for r in rows %}<option value="{{r['id']}}">{{r[label]}}</option>{% endfor %}</select>{% endmacro %}
{% macro choose(name, options, current='') %}<select name="{{name}}">{% for o in options %}<option {{'selected' if o==current}}>{{o}}</option>{% endfor %}</select>{% endmacro %}

<h1>Campus Transport Information Portal</h1>
{% for m in get_flashed_messages() %}<p><b>{{m}}</b></p>{% endfor %}
{% if user %}<nav>{% for p in pages %}<a href="/{{p}}">{{p|title}}</a>{% endfor %}</nav>
<form method="post" action="/logout"><input type="hidden" name="token" value="{{token}}"><button>Log out</button></form>
<h2>{{page|title}}</h2>{% endif %}
{% set admin = user and user['role']=='admin' %}

{% if page=='login' %}
<form method="post"><input type="hidden" name="token" value="{{token}}">{{inp('name')}}{{inp('password', type='password')}}<button>Log in</button></form>

{% elif page in ('schedules','trips') %}
 {% if page=='schedules' %}<form><input name="search" placeholder="Origin, destination or stop"><input name="day" type="date"><button>Search</button></form>
  {% if admin %}<h3>New trip</h3>{{start('add_trip')}}
  <select name="route" required>{% for r in data.routes %}<option value="{{r['id']}}">{{r['origin']}} to {{r['destination']}}</option>{% endfor %}</select>
  {{pick('bus', data.buses, 'plate')}}{{pick('driver', data.drivers, 'name')}}{{inp('date', type='date')}}{{inp('time', type='time')}}<button>Create trip</button></form>{% endif %}
 {% endif %}
 {% for t in data.trips %}<div class="row">{{t['origin']}} to {{t['destination']}}, {{t['date']}} {{t['time']}}, {{t['plate']}}, {{t['driver']}} ({{t['status']}})
  {% if admin or page=='trips' %}{{start('status', t['id'])}}{{choose('status', ['started','delayed','completed','cancelled'])}}<button>Update status</button></form>{% endif %}
  {% if admin %}{{start('edit_trip', t['id'])}}{{inp('date', t['date'], 'date')}}{{inp('time', t['time'], 'time')}}<button>Reschedule</button></form>{% endif %}
 </div>{% else %}<p>No trips found.</p>{% endfor %}

{% elif page=='routes' %}
 {{start('add_route')}}{{inp('origin')}}{{inp('destination')}}{{inp('stops')}}<button>Add route</button></form>
 {% for r in data.rows %}<div class="row">{{start('edit_route', r['id'])}}{{inp('origin', r['origin'])}}{{inp('destination', r['destination'])}}{{inp('stops', r['stops'])}}<button>Save</button></form>
 {{start('delete_route', r['id'])}}<button>Delete</button></form></div>{% endfor %}

{% elif page=='buses' %}
 {{start('add_bus')}}{{inp('plate')}}{{inp('seats', type='number')}}<button>Add bus</button></form>
 {% for b in data.rows %}<div class="row">{{'Active' if b['active'] else 'Inactive'}}{{start('edit_bus', b['id'])}}{{inp('plate', b['plate'])}}{{inp('seats', b['seats'], 'number')}}<button>Save</button></form>
 {{start('toggle', b['id'])}}<input type="hidden" name="table" value="buses"><button>Activate / deactivate</button></form></div>{% endfor %}

{% elif page=='users' %}
 {{start('add_user')}}{{inp('name')}}{{inp('password', type='password')}}{{choose('role', ['passenger','driver','admin'])}}<button>Add user</button></form>
 {% for u in data.rows %}<div class="row">{{u['name']}} ({{'active' if u['active'] else 'inactive'}})
 {{start('edit_user', u['id'])}}{{choose('role', ['passenger','driver','admin'], u['role'])}}<button>Save role</button></form>
 {{start('toggle', u['id'])}}<input type="hidden" name="table" value="users"><button>Activate / deactivate</button></form></div>{% endfor %}

{% elif page=='password' %}
 {{start('password')}}{{inp('current', type='password')}}{{inp('new', type='password')}}{{inp('confirm', type='password')}}<button>Change password</button></form>

{% elif page=='faults' %}
 {{start('fault')}}{{pick('bus', data.buses, 'plate')}}{{inp('detail')}}<button>Report fault</button></form>

{% elif page=='requests' %}
 {% if not admin %}{{start('ask')}}{{inp('detail')}}<button>Submit request</button></form>{% endif %}
 {% for r in data.rows %}<div class="row">{{r['name']}}: {{r['detail']}} ({{r['status']}})
 {% if admin and r['status']=='pending' %}{{start('decide', r['id'])}}<button name="status" value="approved">Approve</button><button name="status" value="rejected">Reject</button></form>{% endif %}</div>{% endfor %}

{% elif page=='feedback' %}
 {% if not admin %}{{start('feedback')}}{{inp('detail')}}<button>Send feedback</button></form>{% endif %}
 {% for r in data.rows %}<div class="row">{{r['name']}}: {{r['detail']}} ({{r['status']}}) {{r['reply']}}
 {% if admin %}{{start('reply', r['id'])}}{{inp('reply', r['reply'])}}{{choose('status', ['answered','closed'])}}<button>Save reply</button></form>{% endif %}</div>{% endfor %}

{% elif page=='announcements' %}
 {{start('post')}}{{inp('detail')}}<button>Post</button></form>
 {% for p in data.rows %}<div class="row">{{start('edit_post', p['id'])}}{{inp('detail', p['detail'])}}<button>Save</button></form>
 {{start('send', p['id'])}}{{choose('target', ['all','passenger','driver'])}}<button>Send</button></form></div>{% endfor %}

{% elif page=='notices' %}
 {% for n in data.rows %}<div class="row">{{n['detail']}}</div>{% else %}<p>No notices.</p>{% endfor %}

{% elif page=='reports' %}
 <form>{{inp('start', type='date')}}{{inp('end', type='date')}}<button>Generate report</button></form>
 {% for label, n in data.items() %}<div class="row">{{label}}: {{n}}</div>{% endfor %}
{% endif %}
"""

setup()

if __name__ == "__main__":
    app.run()
