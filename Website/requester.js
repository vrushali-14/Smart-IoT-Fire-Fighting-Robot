import { initializeApp } from
"https://www.gstatic.com/firebasejs/12.0.0/firebase-app.js";

import {
    getDatabase,
    ref,
    push,
    set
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


async function getLocationName(latitude, longitude) {
    try {
        const url =
            `https://nominatim.openstreetmap.org/reverse?format=jsonv2&lat=${latitude}&lon=${longitude}`;

        const response = await fetch(url);

        if (!response.ok) {
            throw new Error("Location lookup failed");
        }

        const data = await response.json();

        return (
            data.name ||
            data.address?.suburb ||
            data.address?.town ||
            data.address?.city ||
            data.address?.village ||
            data.address?.municipality ||
            data.display_name ||
            "Location name unavailable"
        );

    } catch (error) {
        console.error("Location lookup error:", error);
        return "Location name unavailable";
    }
}


let fireLatitude = null;
let fireLongitude = null;
let map;
let marker;

function selectLocation() {

    if (!map) {

        map = L.map("map").setView(
            [20.5937, 78.9629],
            5
        );

        L.tileLayer(
            "https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png",
            {
                attribution: "&copy; OpenStreetMap contributors"
            }
        ).addTo(map);


        map.on("click", function(e) {

            fireLatitude = e.latlng.lat;
            fireLongitude = e.latlng.lng;


            if (marker) {
                map.removeLayer(marker);
            }


            marker = L.marker([
                fireLatitude,
                fireLongitude
            ]).addTo(map);


            document.getElementById(
                "locationStatus"
            ).innerHTML =
                "📍 Fire location selected";


            alert(
                "Fire location selected!\n\n" +
                "Latitude: " +
                fireLatitude.toFixed(6) +
                "\nLongitude: " +
                fireLongitude.toFixed(6)
            );

        });

    }

    map.invalidateSize();
}

// Get current location
function getMyLocation() {

    if (!navigator.geolocation) {

        alert("Location is not supported by this browser.");

        return;
    }


    navigator.geolocation.getCurrentPosition(

        function(position) {

            fireLatitude =
                position.coords.latitude;

            fireLongitude =
                position.coords.longitude;


            document.getElementById(
                "locationStatus"
            ).innerHTML =
                "📍 Location selected successfully";


            alert(
                "Location found!\n\n" +
                "Latitude: " +
                fireLatitude +
                "\nLongitude: " +
                fireLongitude
            );

        },

        function(error) {

            alert(
                "Unable to get location.\n" +
                "Please allow location access."
            );

        }

    );

}


// Report fire
async function reportFire() {

    if (
        fireLatitude === null ||
        fireLongitude === null
    ) {

        alert(
            "Please select the fire location first."
        );

        return;
    }


    const severity =
        document.getElementById(
            "severity"
        ).value;


    const requestRef =
        push(
            ref(db, "fireRequests")
        );

    
const locationName = await getLocationName(
    fireLatitude,
    fireLongitude
);

    set(requestRef, {

        latitude: fireLatitude,

        longitude: fireLongitude,

        locationName: locationName,

        severity: severity,

        status: "PENDING",

        timestamp: Date.now()

    })

    

.then(function() {
    const requestId = requestRef.key;

    document.getElementById("generatedRequestId").value =
        requestId;

    document.getElementById("reportResult").style.display =
        "block";

    document.getElementById("copyMessage").textContent = "";

    document.getElementById("reportResult").scrollIntoView({
        behavior: "smooth",
        block: "center"
    });
})


}


// Make functions available to HTML buttons

window.getMyLocation =
    getMyLocation;

window.reportFire =
    reportFire;

window.selectLocation = selectLocation;

window.copyRequestId = async function() {
    const id = document.getElementById("generatedRequestId").value;
    const message = document.getElementById("copyMessage");

    try {
        await navigator.clipboard.writeText(id);
        message.textContent = "✅ Request ID copied!";
    } catch (error) {
        const input = document.getElementById("generatedRequestId");
        input.focus();
        input.select();

        message.textContent =
            "ID select केला आहे. Ctrl + C दाबून copy कर.";
    }
};
