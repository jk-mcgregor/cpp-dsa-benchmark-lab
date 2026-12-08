/**
 * Interactive Big-O Benchmark Chart & Step-by-Step Algorithm Visualizer.
 */

(function () {
  "use strict";

  let benchmarkPayload = null;
  let chartInstance = null;
  let useLogScale = false;

  // Stepper state
  let originalArray = [];
  let frames = [];
  let currentFrameIndex = 0;
  let playTimer = null;

  const METRIC_META = {
    bubble_sort_us: { label: "Bubble Sort O(n²)", color: "#dc2626" },
    merge_sort_us: { label: "Merge Sort O(n log n)", color: "#16a34a" },
    linked_list_insert_us: { label: "Singly Linked List Insert", color: "#d97706" },
    vector_insert_us: { label: "std::vector Insert", color: "#2563eb" },
    hash_insert_us: { label: "Linear-Probe Hash Insert", color: "#7c3aed" },
    bst_insert_us: { label: "BST Insert", color: "#0891b2" }
  };

  document.addEventListener("DOMContentLoaded", () => {
    bindChartControls();
    bindStepperControls();
    loadBenchmarks();
    rebuildArrayAndFrames();
  });

  // -------------------------------------------------------------------------
  // Part 1: Big-O Benchmark Chart (Chart.js)
  // -------------------------------------------------------------------------

  async function loadBenchmarks() {
    try {
      const resp = await fetch(`./data/benchmarks.json?v=${Date.now()}`);
      if (!resp.ok) {
        throw new Error(`HTTP ${resp.status}`);
      }
      benchmarkPayload = await resp.json();
      renderBenchmarkChart();
    } catch (err) {
      console.error("Could not load benchmarks.json:", err);
    }
  }

  function bindChartControls() {
    document.querySelectorAll(".metric-cb").forEach((cb) => {
      cb.addEventListener("change", renderBenchmarkChart);
    });

    document.getElementById("toggle-scale-btn").addEventListener("click", () => {
      useLogScale = !useLogScale;
      document.getElementById("toggle-scale-btn").textContent = useLogScale
        ? "Scale: Logarithmic"
        : "Scale: Linear";
      renderBenchmarkChart();
    });
  }

  function renderBenchmarkChart() {
    if (!benchmarkPayload || !Array.isArray(benchmarkPayload.results)) {
      return;
    }

    const canvas = document.getElementById("benchmarkChart");
    const ctx = canvas.getContext("2d");

    const labels = benchmarkPayload.results.map((r) => `N = ${r.n}`);
    const selectedMetrics = Array.from(document.querySelectorAll(".metric-cb"))
      .filter((cb) => cb.checked)
      .map((cb) => cb.value);

    const datasets = selectedMetrics.map((key) => {
      const meta = METRIC_META[key] || { label: key, color: "#1d4ed8" };
      return {
        label: meta.label,
        data: benchmarkPayload.results.map((r) => r[key]),
        borderColor: meta.color,
        backgroundColor: meta.color,
        tension: 0.2,
        fill: false
      };
    });

    if (chartInstance) {
      chartInstance.destroy();
    }

    chartInstance = new Chart(ctx, {
      type: "line",
      data: { labels, datasets },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        interaction: { mode: "index", intersect: false },
        scales: {
          y: {
            type: useLogScale ? "logarithmic" : "linear",
            beginAtZero: !useLogScale,
            title: { display: true, text: "Runtime (Microseconds, us)" }
          }
        }
      }
    });
  }

  // -------------------------------------------------------------------------
  // Part 2: Interactive Algorithm Stepper
  // -------------------------------------------------------------------------

  function bindStepperControls() {
    const sizeRange = document.getElementById("size-range");
    const speedRange = document.getElementById("speed-range");
    const algoSelect = document.getElementById("algo-select");
    const distSelect = document.getElementById("dist-select");
    const targetInput = document.getElementById("target-input");

    sizeRange.addEventListener("input", () => {
      document.getElementById("size-label").textContent = sizeRange.value;
      stopPlayback();
      rebuildArrayAndFrames();
    });

    speedRange.addEventListener("input", () => {
      document.getElementById("speed-label").textContent = speedRange.value;
    });

    algoSelect.addEventListener("change", () => {
      stopPlayback();
      const isBinarySearch = algoSelect.value === "binary_search";
      document.getElementById("target-row").classList.toggle("hidden", !isBinarySearch);
      rebuildArrayAndFrames(false);
    });

    distSelect.addEventListener("change", () => {
      stopPlayback();
      rebuildArrayAndFrames();
    });

    targetInput.addEventListener("change", () => {
      stopPlayback();
      rebuildArrayAndFrames(false);
    });

    document.getElementById("play-btn").addEventListener("click", startPlayback);
    document.getElementById("pause-btn").addEventListener("click", stopPlayback);
    document.getElementById("step-btn").addEventListener("click", () => {
      stopPlayback();
      stepForwardOnce();
    });
    document.getElementById("reset-btn").addEventListener("click", () => {
      stopPlayback();
      rebuildArrayAndFrames();
    });
  }

  function generateArray(size, dist) {
    const arr = [];
    for (let i = 0; i < size; i++) {
      arr.push(Math.round(((i + 1) / size) * 100));
    }

    if (dist === "reversed") {
      arr.reverse();
    } else if (dist === "random") {
      for (let i = arr.length - 1; i > 0; i--) {
        const j = Math.floor(Math.random() * (i + 1));
        const tmp = arr[i];
        arr[i] = arr[j];
        arr[j] = tmp;
      }
    } else if (dist === "nearly_sorted") {
      const swaps = Math.max(1, Math.floor(size / 10));
      for (let s = 0; s < swaps; s++) {
        const idx = Math.floor(Math.random() * (size - 1));
        const tmp = arr[idx];
        arr[idx] = arr[idx + 1];
        arr[idx + 1] = tmp;
      }
    }
    return arr;
  }

  function rebuildArrayAndFrames(generateNewArray = true) {
    const size = parseInt(document.getElementById("size-range").value, 10);
    const dist = document.getElementById("dist-select").value;
    const algo = document.getElementById("algo-select").value;

    if (generateNewArray || originalArray.length !== size) {
      originalArray = generateArray(size, dist);
    }

    currentFrameIndex = 0;
    if (algo === "bubble") {
      frames = buildBubbleSortFrames([...originalArray]);
    } else if (algo === "merge") {
      frames = buildMergeSortFrames([...originalArray]);
    } else {
      const sortedForSearch = [...originalArray].sort((a, b) => a - b);
      const targetVal = parseInt(document.getElementById("target-input").value, 10) || sortedForSearch[Math.floor(sortedForSearch.length / 2)];
      frames = buildBinarySearchFrames(sortedForSearch, targetVal);
    }

    renderCurrentFrame();
  }

  function buildBubbleSortFrames(arr) {
    const list = [];
    let comparisons = 0;
    let swaps = 0;
    const n = arr.length;

    list.push({
      array: [...arr],
      compare: [],
      swap: [],
      found: [],
      comparisons,
      swaps,
      text: "Initial array ready for Bubble Sort."
    });

    for (let i = 0; i < n - 1; i++) {
      for (let j = 0; j < n - 1 - i; j++) {
        comparisons++;
        list.push({
          array: [...arr],
          compare: [j, j + 1],
          swap: [],
          found: [],
          comparisons,
          swaps,
          text: `Comparing index ${j} (${arr[j]}) and index ${j + 1} (${arr[j + 1]}).`
        });

        if (arr[j] > arr[j + 1]) {
          const tmp = arr[j];
          arr[j] = arr[j + 1];
          arr[j + 1] = tmp;
          swaps++;
          list.push({
            array: [...arr],
            compare: [],
            swap: [j, j + 1],
            found: [],
            comparisons,
            swaps,
            text: `Swapped indices ${j} and ${j + 1}.`
          });
        }
      }
    }

    list.push({
      array: [...arr],
      compare: [],
      swap: [],
      found: arr.map((_, idx) => idx),
      comparisons,
      swaps,
      text: "Bubble Sort complete!"
    });
    return list;
  }

  function buildMergeSortFrames(arr) {
    const list = [];
    let comparisons = 0;
    let swaps = 0;

    list.push({
      array: [...arr],
      compare: [],
      swap: [],
      found: [],
      comparisons,
      swaps,
      text: "Initial array ready for Merge Sort."
    });

    function merge(left, mid, right) {
      const leftPart = arr.slice(left, mid + 1);
      const rightPart = arr.slice(mid + 1, right + 1);
      let i = 0;
      let j = 0;
      let k = left;

      while (i < leftPart.length && j < rightPart.length) {
        comparisons++;
        list.push({
          array: [...arr],
          compare: [left + i, mid + 1 + j],
          swap: [],
          found: [],
          comparisons,
          swaps,
          text: `Merging: comparing ${leftPart[i]} and ${rightPart[j]}.`
        });

        if (leftPart[i] <= rightPart[j]) {
          arr[k] = leftPart[i++];
        } else {
          arr[k] = rightPart[j++];
        }
        swaps++;
        list.push({
          array: [...arr],
          compare: [],
          swap: [k],
          found: [],
          comparisons,
          swaps,
          text: `Wrote ${arr[k]} into position ${k}.`
        });
        k++;
      }

      while (i < leftPart.length) {
        arr[k] = leftPart[i++];
        swaps++;
        list.push({
          array: [...arr],
          compare: [],
          swap: [k],
          found: [],
          comparisons,
          swaps,
          text: `Copied remaining left value ${arr[k]} to index ${k}.`
        });
        k++;
      }

      while (j < rightPart.length) {
        arr[k] = rightPart[j++];
        swaps++;
        list.push({
          array: [...arr],
          compare: [],
          swap: [k],
          found: [],
          comparisons,
          swaps,
          text: `Copied remaining right value ${arr[k]} to index ${k}.`
        });
        k++;
      }
    }

    function divide(left, right) {
      if (left >= right) return;
      const mid = Math.floor((left + right) / 2);
      divide(left, mid);
      divide(mid + 1, right);
      merge(left, mid, right);
    }

    divide(0, arr.length - 1);

    list.push({
      array: [...arr],
      compare: [],
      swap: [],
      found: arr.map((_, idx) => idx),
      comparisons,
      swaps,
      text: "Merge Sort complete!"
    });
    return list;
  }

  function buildBinarySearchFrames(sortedArr, target) {
    const list = [];
    let comparisons = 0;
    let lo = 0;
    let hi = sortedArr.length - 1;

    list.push({
      array: [...sortedArr],
      compare: [],
      swap: [],
      found: [],
      comparisons,
      swaps: 0,
      text: `Sorted array prepared. Searching for target ${target}.`
    });

    while (lo <= hi) {
      const mid = Math.floor((lo + hi) / 2);
      comparisons++;
      list.push({
        array: [...sortedArr],
        compare: [lo, mid, hi],
        swap: [],
        found: [],
        comparisons,
        swaps: 0,
        text: `Window [${lo}..${hi}], checking middle index ${mid} (value ${sortedArr[mid]}).`
      });

      if (sortedArr[mid] === target) {
        list.push({
          array: [...sortedArr],
          compare: [],
          swap: [],
          found: [mid],
          comparisons,
          swaps: 0,
          text: `Found target ${target} at index ${mid} in ${comparisons} comparisons!`
        });
        return list;
      }

      if (sortedArr[mid] < target) {
        lo = mid + 1;
      } else {
        hi = mid - 1;
      }
    }

    list.push({
      array: [...sortedArr],
      compare: [],
      swap: [],
      found: [],
      comparisons,
      swaps: 0,
      text: `Target ${target} not found after ${comparisons} comparisons.`
    });
    return list;
  }

  function renderCurrentFrame() {
    if (frames.length === 0) return;
    const frame = frames[currentFrameIndex];
    const stage = document.getElementById("bars-stage");

    const maxVal = Math.max(100, ...frame.array);
    stage.innerHTML = frame.array
      .map((val, idx) => {
        const heightPct = Math.max(6, Math.round((val / maxVal) * 100));
        let cls = "bar";
        if (frame.found.includes(idx)) cls += " is-found";
        else if (frame.swap.includes(idx)) cls += " is-swap";
        else if (frame.compare.includes(idx)) cls += " is-compare";
        return `<div class="${cls}" style="height:${heightPct}%" title="Index ${idx}: ${val}"></div>`;
      })
      .join("");

    document.getElementById("stat-comparisons").textContent = String(frame.comparisons);
    document.getElementById("stat-swaps").textContent = String(frame.swaps);
    document.getElementById("stat-step").textContent = `${currentFrameIndex + 1} / ${frames.length}`;
    document.getElementById("step-description").textContent = frame.text;
  }

  function stepForwardOnce() {
    if (currentFrameIndex + 1 < frames.length) {
      currentFrameIndex++;
      renderCurrentFrame();
    } else {
      stopPlayback();
    }
  }

  function startPlayback() {
    if (playTimer !== null) return;
    if (currentFrameIndex >= frames.length - 1) {
      currentFrameIndex = 0;
      renderCurrentFrame();
    }

    const tick = () => {
      if (currentFrameIndex + 1 < frames.length) {
        currentFrameIndex++;
        renderCurrentFrame();
        const delay = parseInt(document.getElementById("speed-range").value, 10) || 120;
        playTimer = setTimeout(tick, delay);
      } else {
        stopPlayback();
      }
    };

    const delay = parseInt(document.getElementById("speed-range").value, 10) || 120;
    playTimer = setTimeout(tick, delay);
  }

  function stopPlayback() {
    if (playTimer !== null) {
      clearTimeout(playTimer);
      playTimer = null;
    }
  }
})();
