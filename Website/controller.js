
import { initializeApp } from
"https://www.gstatic.com/firebasejs/12.0.0/firebase-app.js";

import {
    getDatabase, ref, onValue, get, update
} from
"https://www.gstatic.com/firebasejs/12.0.0/firebase-database.js";

import {
    getAuth, onAuthStateChanged, signOut
} from
"https://www.gstatic.com/firebasejs/12.0.0/firebase-auth.js";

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
const auth = getAuth(app);

const requestsDiv = document.getElementById("requests");
const loading = document.getElementById("loading");
const missionStatus = document.getElementById("missionStatus");

// Controller fire location map
let controllerMap = null;
let controllerMarker = null;

function showControllerMap(latitude, longitude, location) {
    const lat = Number(latitude);
    const lon = Number(longitude);

    if (!Number.isFinite(lat) || !Number.isFinite(lon) ||
        lat < -90 || lat > 90 || lon < -180 || lon > 180) {
        alert("Invalid fire location.");
        return;
    }

    if (!controllerMap) {
        controllerMap = L.map("controllerMap").setView([lat, lon], 15);

        L.tileLayer(
            "https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png",
            {
                attribution: "&copy; OpenStreetMap contributors"
            }
        ).addTo(controllerMap);
    }

    if (controllerMarker) {
        controllerMarker.setLatLng([lat, lon]);
    } else {
        controllerMarker = L.marker([lat, lon]).addTo(controllerMap);
    }

    controllerMarker.bindPopup(
    "🔥 Reported Fire Location<br>" +
    "📍 " + (locationName || "Location name unavailable")
).openPopup();
    controllerMap.setView([lat, lon], 15);

    document.getElementById("controllerMap").scrollIntoView({
        behavior: "smooth",
        block: "center"
    });

    setTimeout(() => controllerMap.invalidateSize(), 200);
}

let requestsListenerStarted = false;

// Check whether controller is logged in
onAuthStateChanged(auth, (user) => {
    if (!user) {
        window.location.replace("login.html");
        return;
    }

    document.getElementById("controllerEmail").textContent =
        user.email || "Authorized Controller";

    if (!requestsListenerStarted) {
        requestsListenerStarted = true;
        loadFireRequests();
    }
    const notificationButton =
    document.getElementById("enableNotifications");

notificationButton.addEventListener("click", async () => {
    if (!("Notification" in window)) {
        alert("This browser does not support notifications.");
        return;
    }

    const permission = await Notification.requestPermission();

    if (permission === "granted") {
        alert("Notifications enabled successfully!");
    } else {
        alert("Please allow notifications in browser settings.");
    }
});
});

// Display incoming fire requests
function loadFireRequests() {
    let knownRequestIds = new Set();
    let firstRequestLoad = true;
    onValue(ref(db, "fireRequests"), (snapshot) => {
        requestsDiv.replaceChildren();

        if (!snapshot.exists()) {
    loading.textContent = "No fire requests found.";

    if (firstRequestLoad) {
        knownRequestIds = new Set();
        firstRequestLoad = false;
    }

    return;
}
        loading.textContent = "";
        const currentRequestIds = new Set();

snapshot.forEach((child) => {
    const id = child.key;
    currentRequestIds.add(id);

    if (!firstRequestLoad && !knownRequestIds.has(id)) {
        if ("Notification" in window &&
            Notification.permission === "granted") {
            new Notification("🔥 New Fire Request", {
                body: "A new fire request has been received."
            });
        }
    }
});

knownRequestIds = currentRequestIds;
firstRequestLoad = false;
        snapshot.forEach((child) => {
            const id = child.key;
            const data = child.val();

            const card = document.createElement("div");
            card.className = "box";

            const title = document.createElement("h3");
            title.textContent = "🚨 Fire Request";

           
const location = document.createElement("p");
location.textContent =
    "📍 Location: " +
    (data.locationName || "Location name unavailable") +
    " | Latitude: " + data.latitude +
    " | Longitude: " + data.longitude;


            const severity = document.createElement("p");
            severity.textContent = "Severity: " + data.severity;

            const status = document.createElement("p");
            status.textContent = "Status: " + data.status;

            card.append(title, location, severity, status);

            // View this request's fire location
            const mapButton = document.createElement("button");
            mapButton.textContent = "📍 VIEW FIRE LOCATION";

            mapButton.addEventListener("click", () => {
                showControllerMap(
    data.latitude,
    data.longitude,
    data.locationName
);
            });

            card.appendChild(mapButton);

            // Accept pending requests
            if (data.status === "PENDING") {
                const accept = document.createElement("button");
                accept.textContent = "ACCEPT MISSION";

                accept.addEventListener("click", () => {
                    acceptMission(id);
                });

                card.appendChild(accept);
            }

            requestsDiv.appendChild(card);
        });
    }, (error) => {
        loading.textContent =
            "Could not load requests: " + error.message;
    });
}

// Accept a fire request
async function acceptMission(id) {
    try {
        const result = await get(ref(db, "fireRequests/" + id));

        if (!result.exists()) {
            alert("Fire request not found.");
            return;
        }

        const fire = result.val();

        await update(ref(db, "mission"), {
    targetLat: Number(fire.latitude),
    targetLon: Number(fire.longitude),
    activeRequestId: id,
    startCommand: false,
    emergencyStop: false,
    missionStatus: "READY"
});

        await update(ref(db, "fireRequests/" + id), {
            status: "ACCEPTED"
        });

        missionStatus.textContent =
            "Mission accepted. Target location saved.";

        alert("Mission accepted successfully!");
    } catch (error) {
        alert("Error: " + error.message);
    }
}

// Start command
async function startRobot() {
    try {
        const missionSnap = await get(ref(db, "mission"));

        if (!missionSnap.exists() ||
            !missionSnap.val().activeRequestId) {
            alert("Please ACCEPT a fire request first!");
            return;
        }

        const id = missionSnap.val().activeRequestId;

        await update(ref(db, "mission"), {
            startCommand: true,
            emergencyStop: false,
            missionStatus: "IN_PROGRESS"
        });

        await update(ref(db, "fireRequests/" + id), {
            status: "IN PROGRESS"
        });

        missionStatus.textContent = "Mission in progress.";
        alert("START command sent successfully!");

    } catch (error) {
        alert("START failed: " + error.message);
    }
}

// Emergency STOP command
async function stopRobot() {
    try {
        const missionSnap = await get(ref(db, "mission"));

        if (!missionSnap.exists()) {
            alert("Mission data not found!");
            return;
        }

        const mission = missionSnap.val();
        const id = mission.activeRequestId;

        await update(ref(db, "mission"), {
            emergencyStop: true,
            startCommand: false,
            missionStatus: "STOPPED"
        });

        if (id) {
            await update(ref(db, "fireRequests/" + id), {
                status: "STOPPED"
            });
        }

        missionStatus.textContent = "Emergency STOP sent.";
        alert("EMERGENCY STOP sent successfully!");

    } catch (error) {
        alert("STOP failed: " + error.message);
    }
}

// Controller logout
async function logoutController() {
    try {
        await signOut(auth);
        window.location.replace("login.html");
    } catch (error) {
        alert("Logout failed: " + error.message);
    }
}

window.startRobot = startRobot;
window.stopRobot = stopRobot;
window.logoutController = logoutController;
