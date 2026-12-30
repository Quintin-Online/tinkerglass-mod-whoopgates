<script lang="ts">
  import type { PanelClient } from "#tg/panel";
  import contract from "../contract.json";
  import { type Answer, fresh, save, tooAlike } from "./gates.ts";
  import { picture } from "./picture.ts";

  let { client }: { client: PanelClient } = $props();
  const { shapes, sizes, colours, sides, alike, max } = contract.gate, papers = contract.paper.names;
  const PICKS = [["shape", "Shape", shapes], ["size", "Size", sizes], ["colour", "Colour", colours], ["side", "Side", sides]] as const;
  const VIEW = 1120;                            // a large gate and its AprilTag fit in it
  const word = (w: string) => w[0].toUpperCase() + w.slice(1);

  let gates = $state([fresh(0)]);
  let paper = $state(papers[0]);
  let saving = $state(false);
  let answer = $state<Answer | null>(null);     // to what is chosen now

  const add = () => { gates.push(fresh(gates.length)); answer = null; };
  const remove = (i: number) => { gates.splice(i, 1); answer = null; };
  const changed = () => { answer = null; };
  async function send() {
    saving = true;
    answer = null;
    answer = await save(client, $state.snapshot(gates), paper);
    saving = false;
  }
</script>

<section class="stack">
  <ol class="gates">
    {#each gates as gate, i}
      {@const p = picture(gate)}
      <li class="gate">
        <svg viewBox="{p.middle.x - VIEW / 2} {p.middle.y - VIEW / 2} {VIEW} {VIEW}" role="img" aria-label="A {gate.colour} {gate.shape}, {gate.side} its AprilTag">
          <path d={p.path} stroke={p.colour} />
          <rect class="paper" x={p.tag.x - p.tag.size / 2} y={p.tag.y - p.tag.size / 2} width={p.tag.size} height={p.tag.size} />
          <rect class="tag" x={p.tag.x - p.tag.size * 0.32} y={p.tag.y - p.tag.size * 0.32} width={p.tag.size * 0.64} height={p.tag.size * 0.64} />
        </svg>
        <div class="picks">
          <div class="row head"><strong>Gate {i + 1}</strong>
            {#if gates.length > 1}<button type="button" class="link small" onclick={() => remove(i)} disabled={saving} aria-label="Remove gate {i + 1}">Remove</button>{/if}
          </div>
          <div class="row">
            {#each PICKS as [key, label, words]}
              <label class="small">{label}
                <select bind:value={gate[key]} onchange={changed} disabled={saving}>
                  {#each words as w}<option value={w}>{word(w)}</option>{/each}
                </select>
              </label>
            {/each}
          </div>
        </div>
      </li>
    {/each}
  </ol>
  <div><button type="button" onclick={add} disabled={saving || gates.length >= max}>Add a gate</button></div>
  {#if tooAlike(gates)}
    <p class="small warn">Only {alike} gates can look exactly the same.</p>
  {/if}
  <div class="row">
    <label class="small">Paper
      <select bind:value={paper} onchange={changed} disabled={saving}>{#each papers as p}<option value={p}>{p}</option>{/each}</select>
    </label>
    <button type="button" class="primary" onclick={send} disabled={saving}>{saving ? "Saving…" : "Save to goggles"}</button>
    <span class="small muted">Puts the PDF on the microSD card.</span>
  </div>
  <div role="status">
    {#if answer && "problem" in answer}
      <div class="note warn small"><strong>Nothing to print yet</strong><span>{answer.problem}</span></div>
    {:else if answer}
      <div class="note small">
        <strong>Saved as {contract.card.folder}/{answer.file}</strong>
        <span>Copy it from the microSD card, or download it with AirDrop. Print it at 100 % size.</span>
      </div>
    {/if}
  </div>
  <details class="small">
    <summary>How to play</summary>
    <ol class="how">
      <li>Print the PDF, put the AprilTags up and calibrate the lens. Then switch <strong>Show gates</strong> on.</li>
      <li>Choose a <strong>Game</strong> in the goggles' menu and close it.</li>
      <li>The first time you see LEARNING TRACK: fly through all gates once, and then through the first one again. After TRACK READY you can play.</li>
    </ol>
    <p>The track stays saved. When you have moved the gates, switch <strong>Learn track</strong> on.</p>
    <ul class="how">
      <li><strong>Race</strong>: 3, 5 or 10 laps against the clock. It starts and ends at the first gate, and your last races stay on the left.</li>
      <li><strong>Practice</strong>: laps without an end.</li>
      <li><strong>Time Attack</strong>: after 3, 2, 1, GO fly through as many gates as you can in 30, 60 or 90 seconds, in any order.</li>
      <li><strong>Chase the Gates</strong>: the same, but only the gate that is told on the left counts. Below it is the one after it.</li>
    </ul>
    <p>To play Time Attack or Chase the Gates again, fly through the first gate, from when FLY GATE 1 TO RESTART is shown. Your last games stay on the left, and the record is kept until you learn another track.</p>
  </details>
</section>

<style>
  p, ol { margin: 0; }
  strong { font-weight: 560; }
  .how { margin: 8px 0; padding-left: 20px; }
  .gates { display: grid; gap: 14px; padding: 0; list-style: none; }
  .gate { display: flex; align-items: center; gap: 14px; }
  .gate svg { flex: none; width: 88px; height: 88px; border-radius: 10px; background: #262626; }
  .gate path { fill: none; stroke-width: 44; stroke-linecap: round; stroke-linejoin: round; }
  .paper { fill: #fff; }
  .tag { fill: #000; }
  .picks { display: grid; gap: 6px; min-width: 0; }
  label { display: grid; gap: 4px; }
  .row { align-items: end; }
  .row.head { align-items: baseline; min-height: 24px; }
  [role="status"]:empty { display: none; }
</style>
