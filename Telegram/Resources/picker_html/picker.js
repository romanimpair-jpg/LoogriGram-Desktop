// LoogriGram: the picker draws OpenStreetMap's standard tiles with Leaflet
// (BSD-2, bundled as leaflet.js and leaflet.css) instead of Mapbox GL, which
// it loaded from api.mapbox.com with Telegram's token. OpenStreetMap's tile
// policy: tiles from exactly tile.openstreetmap.org, the credit always on the
// map (Leaflet's attribution control), nothing fetched ahead of the view.
// The page never reads where the user is: the locate button only tells the
// app, which asks Windows once (location_picker.cpp).
var LocationPicker = {
	startZoom: 15,
	notify: function(message) {
		if (window.external && window.external.invoke) {
			window.external.invoke(JSON.stringify(message));
		}
	},
	frameKeyDown: function (e) {
		const keyW = (e.key === 'w')
			|| (e.code === 'KeyW')
			|| (e.keyCode === 87);
		const keyQ = (e.key === 'q')
			|| (e.code === 'KeyQ')
			|| (e.keyCode === 81);
		const keyM = (e.key === 'm')
			|| (e.code === 'KeyM')
			|| (e.keyCode === 77);
		if ((e.metaKey || e.ctrlKey) && (keyW || keyQ || keyM)) {
			e.preventDefault();
			LocationPicker.notify({
				event: 'keydown',
				modifier: e.ctrlKey ? 'ctrl' : 'cmd',
				key: keyW ? 'w' : keyQ ? 'q' : 'm',
			});
		} else if (e.key === 'Escape' || e.keyCode === 27) {
			e.preventDefault();
			LocationPicker.notify({
				event: 'keydown',
				key: 'escape',
			});
		}
	},
	isNight: function() {
		var html = document.getElementsByTagName('html')[0];
		return html.style.getPropertyValue('--td-night') == '1';
	},
	applyNight: function() {
		document.body.classList.toggle('night', LocationPicker.isNight());
	},
	updateStyles: function (styles) {
		if (LocationPicker.styles !== styles) {
			LocationPicker.styles = styles;
			document.getElementsByTagName('html')[0].style = styles;
			LocationPicker.applyNight();
		}
	},
	init: function (params) {
		var map = L.map('map', {
			minZoom: 2,
			maxZoom: 19,
			worldCopyJump: true,
		});
		L.tileLayer('https://tile.openstreetmap.org/{z}/{x}/{y}.png', {
			maxZoom: 19,
			attribution: '&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a> contributors',
		}).addTo(map);
		LocationPicker.map = map;
		if (params.center) {
			map.setView(params.center, LocationPicker.startZoom);
		} else if (params.bounds) {
			map.fitBounds(params.bounds);
		} else {
			map.setView([20, 0], 2);
		}
		LocationPicker.addLocateControl(params.locateTitle);
		LocationPicker.applyNight();
		LocationPicker.createMarker();
		LocationPicker.trackMovement();
		LocationPicker.initSearchVenueRipple();
		LocationPicker.notifyCenter('move_end');
	},
	addLocateControl: function (title) {
		var Locate = L.Control.extend({
			options: { position: 'topright' },
			onAdd: function () {
				var bar = L.DomUtil.create('div', 'leaflet-bar');
				var button = L.DomUtil.create('a', 'locate_button', bar);
				button.href = '#';
				button.title = title;
				button.setAttribute('role', 'button');
				button.setAttribute('aria-label', title);
				button.innerHTML = '<svg width="18" height="18" viewBox="0 0 18 18">'
					+ '<circle cx="9" cy="9" r="5" fill="none" stroke="currentColor" stroke-width="2"/>'
					+ '<circle cx="9" cy="9" r="2" fill="currentColor"/>'
					+ '<path d="M9 0v3M9 15v3M0 9h3M15 9h3" stroke="currentColor" stroke-width="2"/>'
					+ '</svg>';
				L.DomEvent.disableClickPropagation(bar);
				L.DomEvent.on(button, 'click', function (e) {
					L.DomEvent.preventDefault(e);
					LocationPicker.notify({ event: 'locate' });
				});
				return bar;
			}
		});
		new Locate().addTo(LocationPicker.map);
	},
	marker: function() {
		return document.getElementById('marker_drop');
	},
	createMarker: function() {
		document.getElementById('marker').style.display = 'flex';
	},
	notifyCenter: function(event) {
		var center = LocationPicker.map.getCenter().wrap();
		LocationPicker.notify({
			event: event,
			latitude: center.lat,
			longitude: center.lng
		});
	},
	clearMovingTimer: function() {
		if (LocationPicker.clearMovingTimeoutId) {
			clearTimeout(LocationPicker.clearMovingTimeoutId);
			LocationPicker.clearMovingTimeoutId = 0;
		}
	},
	startMovingTimer: function(done) {
		LocationPicker.clearMovingTimer();
		LocationPicker.clearMovingTimeoutId = setTimeout(done, 500);
	},
	trackMovement: function() {
		LocationPicker.map.on('movestart', function() {
			LocationPicker.marker().classList.add('moving');
			LocationPicker.clearMovingTimer();
			LocationPicker.toggleSearchVenues(false);
			LocationPicker.notify({ event: 'move_start' });
		});
		LocationPicker.map.on('moveend', function() {
			LocationPicker.startMovingTimer(function() {
				LocationPicker.marker().classList.remove('moving');
				LocationPicker.notifyCenter('move_end');
			});
		});
	},
	narrowTo: function (point) {
		LocationPicker.map.flyTo(point, LocationPicker.startZoom);
	},
	send: function () {
		LocationPicker.notifyCenter('send');
	},
	addRipple: function (button, x, y) {
		const ripple = document.createElement('span');
		ripple.classList.add('ripple');

		const inner = document.createElement('span');
		inner.classList.add('inner');

		var rect = button.getBoundingClientRect();
		x -= rect.x;
		y -= rect.y;

		const mx = button.clientWidth - x;
		const my = button.clientHeight - y;
		const sq1 = x * x + y * y;
		const sq2 = mx * mx + y * y;
		const sq3 = x * x + my * my;
		const sq4 = mx * mx + my * my;
		const radius = Math.sqrt(Math.max(sq1, sq2, sq3, sq4));

		inner.style.width = inner.style.height = `${2 * radius}px`;
		inner.style.left = `${x - radius}px`;
		inner.style.top = `${y - radius}px`;
		inner.classList.add('inner');

		ripple.addEventListener('animationend', function (e) {
			if (e.animationName === 'fadeOut') {
				ripple.remove();
			}
		});

		ripple.appendChild(inner);
		button.appendChild(ripple);
	},
	stopRipples: function (button) {
		const id = button.id ? button.id : button;
		button = document.getElementById(id);
		const ripples = button.getElementsByClassName('ripple');
		for (var i = 0; i < ripples.length; ++i) {
			const ripple = ripples[i];
			if (!ripple.classList.contains('hiding')) {
				ripple.classList.add('hiding');
			}
		}
	},
	initSearchVenueRipple: function() {
		var button = document.getElementById('search_venues_inner');
		button.addEventListener('mousedown', function (e) {
			LocationPicker.addRipple(e.currentTarget, e.clientX, e.clientY);
			LocationPicker.searchVenuesPressed = true;
		});
		button.addEventListener('mouseup', function (e) {
			const id = e.currentTarget.id;
			setTimeout(function () {
				LocationPicker.stopRipples(id);
			}, 0);
			if (LocationPicker.searchVenuesPressed) {
				LocationPicker.searchVenuesPressed = false;
				LocationPicker.toggleSearchVenues(false);
				LocationPicker.notifyCenter('search_venues');
			}
		});
		button.addEventListener('mouseleave', function (e) {
			LocationPicker.stopRipples(e.currentTarget);
			LocationPicker.searchVenuesPressed = false;
		});
	},
	toggleSearchVenues: function(shown) {
		var button = document.getElementById('search_venues');
		button.classList.toggle('shown', shown);
	},
};
