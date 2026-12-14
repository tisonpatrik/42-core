#!/bin/sh
set -eu

# NGINX writes access.log, GoAccess writes report.html next to it.
touch access.log
chown goaccess .

# The page receives new numbers over a WebSocket, which NGINX passes to port 7890.
# Connections opened by a page of any other website are refused (--origin).
exec su-exec goaccess goaccess access.log \
	--log-format=COMBINED \
	--output=report.html \
	--html-report-title="$DOMAIN_NAME" \
	--real-time-html \
	--ws-url="wss://$DOMAIN_NAME:443/stats/ws" \
	--origin="https://$DOMAIN_NAME" \
	--ping-interval=30 \
	--no-progress
