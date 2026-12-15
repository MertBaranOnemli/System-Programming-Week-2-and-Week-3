# Student Information System

This is my term project for the System Programming course. It is a simple student information system that runs from the command line. I wrote it in C++ and it saves the students in a PostgreSQL database. Everything runs in Docker and I start/stop it with bash scripts (we were not allowed to use docker-compose).

Docker Hub: https://hub.docker.com/r/mertbaranonemli/sis-project-app

## What it does

You can add, list, update and delete students. Each student has:
- id
- name
- surname
- department
- email

## How it works

There are 2 containers:
- `sis-db` -> the official postgres image, this is the database
- `sis-app` -> my C++ program, I made its Dockerfile myself

They are on the same docker network (`sis-net`), so the app can find the database with the name `sis-db`. The database data is kept in a docker volume (`sis-pgdata`) so the students don't get lost when I stop the containers.

## What you need

- Linux (I used Ubuntu) or WSL
- Docker
- Git

You don't need to install a C++ compiler, the program is compiled inside Docker.

## How to run

First clone the repo and make the .env file:

```bash
git clone https://github.com/MertBaranOnemli/System-Programming-Week-2-and-Week-3.git
cd System-Programming-Week-2-and-Week-3
cp .env.example .env
```

You should change the password in `.env`.

Then start everything:

```bash
./scripts/start.sh
```

The first time it takes a few minutes because it downloads the images and builds the program. After that it is faster. You can run it again and it doesn't break anything.

## Using the program

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis get --id 1001
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis delete --id 1001
```

`./sis help` shows all the commands. If you write something wrong (like a bad email or an id that already exists) it gives an error message.

## Scripts

- `scripts/start.sh` - starts the network, volumes, database and app
- `scripts/stop.sh` - stops everything (the data stays)
- `scripts/status.sh` - shows if everything is running
- `scripts/reset.sh` - deletes everything including the data (it asks first)
- `scripts/push.sh` - pushes the image to Docker Hub
- `scripts/test.sh` - runs the tests

## Tests

I wrote unit tests and integration tests (35 in total). To run them:

```bash
./scripts/test.sh
```

The tests also run automatically on GitHub Actions every time I push.

## More info

- `INSTALL.md` - more detailed install steps
- `MANUAL.md` - all the commands explained

## Author

Mert Baran Önemli - 230304048
