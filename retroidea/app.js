let edellisetIdt = null;
let hakuKaynnissa = false;

async function paivitaLeaderboard() {
  if (hakuKaynnissa) return;
  hakuKaynnissa = true;

  try {
    const response = await fetch("/api/scores", {
      cache: "no-store",
    });

    if (!response.ok) {
      throw new Error("HTTP " + response.status);
    }

    const players = await response.json();

    players.sort(
      (a, b) =>
        Number(b.score) - Number(a.score) || Number(b.id) - Number(a.id),
    );

    const nykyisetIdt = new Set(players.map((player) => player.id));

    for (let i = 1; i <= 10; i++) {
      const player = players[i - 1];

      const nimi = document.querySelector(".player" + i);
      const pisteet = document.querySelector(".score" + i);

      if (!nimi || !pisteet) continue;

      // Päivitetään tiedot
      nimi.textContent = player ? player.name : "—";
      pisteet.textContent = player ? Number(player.score).toFixed(2) : "—";
    }

    // Päivitetään ennätys
    const record = document.querySelector(".logo h2");

    if (record) {
      record.textContent = players.length
        ? "record: " + Number(players[0].score).toFixed(2)
        : "record: —";
    }

    edellisetIdt = nykyisetIdt;
  } catch (error) {
    console.error("Leaderboard error:", error);
  } finally {
    hakuKaynnissa = false;
  }
}

// Ensimmäinen lataus
paivitaLeaderboard();

// Tulosten tarkistus 4 sekunnin välein
setInterval(paivitaLeaderboard, 4000);
