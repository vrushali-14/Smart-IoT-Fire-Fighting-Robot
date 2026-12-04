
import { initializeApp } from
"https://www.gstatic.com/firebasejs/12.0.0/firebase-app.js";

import {
    getDatabase,
    ref,
    onValue
} from "https://www.gstatic.com/firebasejs/12.0.0/firebase-database.js";

// Use the SAME Firebase config as requester.js
const firebaseConfig = {
  apiKey: "AIzaSyAEXGnTjblB4gsLR-AJZMekQwvec7xRSEg",
  authDomain: "smart-fire-robot-ba48b.firebaseapp.com",
  databaseURL: "https://smart-fire-robot-ba48b-default-rtdb.asia-southeast1.firebasedatabase.app",
  projectId: "smart-fire-robot-ba48b",
  storageBucket: "smart-fire-robot-ba48b.firebasestorage.app",
  messagingSenderId: "721044099905",
  appId: "1:721044099905:web:158aff2787e108e5e607c0"
};

const app = initializeApp(firebaseConfig);
const db = getDatabase(app);
let trackingMap = null;
let fireMarker = null;

function showFireLocation(latitude, longitude) {
    const lat = Number(latitude);
    const lon = Number(longitude);

    if (!Number.isFinite(lat) || !Number.isFinite(lon) ||
        lat < -90 || lat > 90 || lon < -180 || lon > 180) {
        return;
    }

    if (!trackingMap) {
        trackingMap = L.map("trackingMap").setView([lat, lon], 15);

        L.tileLayer(
            "https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png",
            {
                attribution: "&copy; OpenStreetMap contributors"
            }
        ).addTo(trackingMap);
    }

    if (fireMarker) {
        fireMarker.setLatLng([lat, lon]);
    } else {
        fireMarker = L.marker([lat, lon]).addTo(trackingMap);
    }

    fireMarker.bindPopup("🔥 Reported Fire Location").openPopup();
    trackingMap.setView([lat, lon], 15);

    setTimeout(() => trackingMap.invalidateSize(), 100);
}
window.trackRequest = function () {
    const id = document.getElementById("requestId").value.trim();
    const result = document.getElementById("result");

    if (!id) {
        result.textContent = "Please enter your Request ID.";
        return;
    }

    result.textContent = "Loading request...";

    onValue(ref(db, "fireRequests/" + id), (snapshot) => {
        if (!snapshot.exists()) {
            result.textContent = "Request not found. Check your Request ID.";
            return;
        }

        const data = snapshot.val();
        showFireLocation(data.latitude, data.longitude);

        result.replaceChildren();

        const heading = document.createElement("h2");
        heading.textContent = "Request Details";

        const status = document.createElement("p");
        status.textContent = "Status: " + data.status;

        const severity = document.createElement("p");
        severity.textContent = "Severity: " + data.severity;

        const location = document.createElement("p");
        location.textContent =
            "Latitude: " + data.latitude +
            " | Longitude: " + data.longitude;

        result.append(heading, status, severity, location);
    }, (error) => {
        result.textContent = "Unable to load request: " + error.message;
    });
};
