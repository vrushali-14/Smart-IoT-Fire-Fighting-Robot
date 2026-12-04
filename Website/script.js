import { initializeApp } from
"https://www.gstatic.com/firebasejs/12.0.0/firebase-app.js";

import {
    getDatabase,
    ref,
    set,
    onValue
} from
"https://www.gstatic.com/firebasejs/12.0.0/firebase-database.js";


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

function sendLocation() {

    const lat = Number(document.getElementById("targetLat").value);
    const lon = Number(document.getElementById("targetLon").value);

    set(ref(db, "mission"), {
        targetLat: lat,
        targetLon: lon,
        startCommand: false,
        emergencyStop: false
    })
    .then(() => {
        alert("Fire location sent!");
    })
    .catch((error) => {
        console.error("Firebase Error:", error);
        alert("Error: " + error.message);
    });
}


function startRobot() {

    set(ref(db, "mission/startCommand"), true)
    .then(() => {
        return set(ref(db, "mission/emergencyStop"), false);
    })
    .then(() => {
        alert("Robot START command sent!");
    })
    .catch((error) => {
        console.error("Firebase Error:", error);
        alert("Error: " + error.message);
    });
}


function stopRobot() {

    set(ref(db, "mission/emergencyStop"), true)
    .then(() => {
        return set(ref(db, "mission/startCommand"), false);
    })
    .then(() => {
        alert("Emergency STOP sent!");
    })
    .catch((error) => {
        console.error("Firebase Error:", error);
        alert("Error: " + error.message);
    });
}


window.sendLocation = sendLocation;
window.startRobot = startRobot;
window.stopRobot = stopRobot;
