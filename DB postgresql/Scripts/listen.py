#https://habr.com/ru/post/337420/

import asyncio
import psycopg2

# dbname should be the same for the notifying process
conn = psycopg2.connect(host="79.173.96.138", dbname="test_db", user="tmk", password="tmkdb")
conn.set_isolation_level(psycopg2.extensions.ISOLATION_LEVEL_AUTOCOMMIT)

cursor = conn.cursor()
cursor.execute(f"LISTEN new_object_event;")

q = asyncio.Queue()

def handle_notify():
    conn.poll()
    q.put_nowait(conn.notifies.pop(0))
    #for notify in conn.notifies:
    #    print(notify.payload)
    #conn.notifies.clear()

def print_info(obj_id):
    cursor.execute('SELECT * FROM objects as o WHERE o.obj_generated_id = ' + obj_id + ';')
    records = cursor.fetchall()
    for row in records:
        print(row)

async def print_queue():
    while 1:
        data = await q.get()
        # None is the quit signal
        if data is None:
            return
        else:
            # In a real application we'd do something interesting here (like send to all subscribers),
            # or listen to this queue while keeping a connection open
            print("Notification received: ", data)
            print(data.payload)
            #print_info(data.payload)

def stop_queue():
    print("Stopping queue...")
    q.put_nowait(None)

# It works with uvloop too:
# import uvloop
# loop = uvloop.new_event_loop()
# asyncio.set_event_loop(loop)

loop = asyncio.get_event_loop()
loop.add_reader(conn, handle_notify)
#loop.run_forever()

# We schedule the queue None stop signal to be scheduled on the event loop in 60 second
# loop.call_later(60, stop_queue)
# We run the print_queue() function until it finds the stop signal None on its queue
loop.run_until_complete(print_queue())

conn.close()
 
