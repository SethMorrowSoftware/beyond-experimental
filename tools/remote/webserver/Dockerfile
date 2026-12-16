# Beyond Remote: a deployment as a container image (EXPERIMENTAL).
#
# Apache with the kit's own apache-site.conf, OXT-Beyond Server's engine
# run for each .lc page, the deployment's site/ served and its private/
# beside it. Build it from the deployment's folder, with the unzipped
# Linux server zip in a folder named "server" inside it:
#
#     cd ~/my-deployment
#     unzip ~/Downloads/OXT-Beyond-<version>-linux-x86_64-server.zip -d server
#     docker build -f webserver/Dockerfile -t my-app .
#     docker run -d -p 127.0.0.1:8080:80 -v my-app-state:/srv/app/private/state my-app
#
# (For an arm64 server, the linux-arm64 server zip.) The container
# speaks plain http on port 80: put it behind what ends https for you (a
# proxy on the host, a load balancer), which must send X-Forwarded-Proto,
# and publish the port to that alone, as "127.0.0.1:8080:80" does. The
# volume keeps the sessions, sign-in tokens and counts when the container
# is replaced; without it they start empty each time.
#
# Behind that proxy every caller comes from the proxy's address, so the
# limits by address count them all as one: five wrong passwords from
# anyone would shut the sign-in for everyone. Name the header your proxy
# puts the caller's address in, in the page (remote.lc), before
# remoteServe:
#
#     remoteSetOption "clientAddressHeader", "X-Forwarded-For"
#
# and only when the proxy sets that header itself: a caller could
# otherwise write any address there.
#
# The image holds your private scripts. It is the server: push it only
# to a registry that is yours and private, and give it to nobody you
# would not give the scripts to. Giving it away is distributing the
# engine in it too, under the GPL (the guide's "Licences").
#
# tools/ci/remote_check.py --docker builds this very file and runs its
# checks against the container.

# (Debian's or Ubuntu's: --build-arg BASE=ubuntu:24.04)
ARG BASE=debian:bookworm-slim
FROM ${BASE}

# Apache, and the libraries the engine is linked to
RUN apt-get update \
    && apt-get install -y --no-install-recommends apache2 ca-certificates \
        libfreetype6 libfontconfig1 libpng16-16 zlib1g libbz2-1.0 libexpat1 libbrotli1 libstdc++6 \
    && rm -rf /var/lib/apt/lists/* \
    && a2enmod cgi actions > /dev/null \
    && a2dissite 000-default > /dev/null

COPY server/ /opt/oxt-beyond-server/
COPY site/ /srv/app/site/
COPY private/ /srv/app/private/
COPY webserver/apache-site.conf /srv/app/webserver/apache-site.conf

# The site, with the two folders named for the kit's settings. The
# server's own error log goes to the container's too ("docker logs"):
# that is where the engine's errors are written, each under the
# reference its caller was given. The
# state folder is the web server's user's alone; the scripts in private/
# are root's, which that user can read and not change. The engine is
# oxt-beyond-server; a zip from before that name has it as
# livecode-community-server alone, and it is copied to the new name.
RUN printf '%s\n' \
        'ServerName localhost' \
        '<VirtualHost *:80>' \
        '    Define BEYOND_SITE   /srv/app/site' \
        '    Define BEYOND_ENGINE /opt/oxt-beyond-server' \
        '    Include /srv/app/webserver/apache-site.conf' \
        '    ErrorLog /dev/stderr' \
        '    CustomLog /dev/stdout combined' \
        '</VirtualHost>' > /etc/apache2/sites-available/beyond-remote.conf \
    && a2ensite beyond-remote > /dev/null \
    && sed -i 's|^ErrorLog .*|ErrorLog /dev/stderr|' /etc/apache2/apache2.conf \
    && { [ -f /opt/oxt-beyond-server/oxt-beyond-server ] \
         || cp -p /opt/oxt-beyond-server/livecode-community-server /opt/oxt-beyond-server/oxt-beyond-server; } \
    && chmod 755 /opt/oxt-beyond-server/oxt-beyond-server \
    && rm -rf /srv/app/private/state \
    && mkdir -p /srv/app/private/state \
    && chown -R root:root /srv/app /opt/oxt-beyond-server \
    && chmod -R go-w /srv/app /opt/oxt-beyond-server \
    && chown www-data:www-data /srv/app/private/state \
    && chmod 700 /srv/app/private/state \
    && /opt/oxt-beyond-server/oxt-beyond-server --version > /dev/null 2>&1 || true

VOLUME /srv/app/private/state
EXPOSE 80
STOPSIGNAL SIGWINCH
CMD ["apache2ctl", "-D", "FOREGROUND"]
