#include "FixedPointTestCommon.h"

#include <chrono>
#include <cstdlib>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <process.h>
#endif

using namespace fixedpoint;
using namespace fixedpoint_tests;

#ifndef FIXEDPOINT_BENCHMARK_EXECUTABLE
#define FIXEDPOINT_BENCHMARK_EXECUTABLE ""
#endif

namespace
{
	struct BenchConfig
	{
		std::int32_t InputCount = 4096;
		std::int32_t Iterations = 4 * 1024 * 1024;
		std::int32_t Runs = 10;
		std::int32_t WarmupRuns = 2;
		std::int32_t InnerRepeats = 4;
	};

	struct FixedOnlyRun
	{
		double Seconds = 0.0;
		std::uint64_t Checksum = 0;
	};

	bool IsWithinPerfBudget(const BenchConfig& Config)
	{
		return Config.InputCount == 4096 &&
			Config.Iterations <= 4 * 1024 * 1024 &&
			Config.Runs <= 10 &&
			Config.WarmupRuns > 0 &&
			Config.WarmupRuns <= 2 &&
			Config.InnerRepeats > 1 &&
			Config.InnerRepeats <= 4;
	}

	std::uint64_t MixFixedOnlyBenchValue(const std::uint64_t Sink, const std::uint64_t Value)
	{
		return ((Sink << 7) | (Sink >> 57)) ^ Value ^ 0x9E3779B185EBCA87ull;
	}

	void ConsumeFixedOnlyBenchValue(const std::uint64_t Value, std::uint64_t& Sink)
	{
		Sink = MixFixedOnlyBenchValue(Sink, Value);
	}

	std::uint64_t FinalizeFixedOnlyBenchSink(const std::uint64_t Sink)
	{
		volatile std::uint64_t ObservedSink = Sink;
		return ObservedSink;
	}

	template <typename Kernel>
	FixedOnlyRun RunTimedFixedOnlyBench(const BenchConfig& Config, Kernel&& Fn, std::uint64_t& OptimizationSink)
	{
		std::uint64_t localSink = OptimizationSink;
		for (std::int32_t Warmup = 0; Warmup < Config.WarmupRuns; ++Warmup)
		{
			for (std::int32_t Repeat = 0; Repeat < Config.InnerRepeats; ++Repeat)
			{
				localSink = MixFixedOnlyBenchValue(localSink, Fn());
			}
		}

		const auto Start = std::chrono::steady_clock::now();
		std::uint64_t checksum = 0;
		std::vector<std::uint64_t> measuredChecksums(static_cast<size_t>(Config.InnerRepeats));
		for (std::int32_t Repeat = 0; Repeat < Config.InnerRepeats; ++Repeat)
		{
			checksum = Fn();
			measuredChecksums[static_cast<size_t>(Repeat)] = checksum;
		}
		const auto End = std::chrono::steady_clock::now();
		for (const std::uint64_t measuredChecksum : measuredChecksums)
		{
			localSink = MixFixedOnlyBenchValue(localSink, measuredChecksum);
		}
		ConsumeFixedOnlyBenchValue(localSink, OptimizationSink);
		return {std::chrono::duration<double>(End - Start).count() / static_cast<double>(Config.InnerRepeats), checksum};
	}

	std::vector<double> RunSyntheticPhaseSamples(const BenchConfig& Config, std::uint64_t& Checksum, std::uint64_t* ObservedSink = nullptr)
	{
		std::vector<double> Samples;
		std::uint64_t sink = 0;
		for (std::int32_t Run = 0; Run < Config.Runs; ++Run)
		{
			std::uint64_t optimizationSink = 0;
			std::int32_t invocationCount = 0;
			const auto Result = RunTimedFixedOnlyBench(
				Config,
				[&]() -> std::uint64_t
				{
					++invocationCount;
					return static_cast<std::uint64_t>(Config.Iterations * 131 + invocationCount * 17 + Run);
				},
				optimizationSink);
			Samples.push_back(Result.Seconds);
			Checksum ^= Result.Checksum;
			sink ^= optimizationSink;
		}
		if (ObservedSink != nullptr)
		{
			*ObservedSink = sink;
		}
		return Samples;
	}

	std::string ReadFileText(const std::filesystem::path& Path)
	{
		std::ifstream Input(Path, std::ios::binary);
		std::ostringstream Buffer;
		Buffer << Input.rdbuf();
		return Buffer.str();
	}

	int RunBenchmarkForContractAudit(const std::filesystem::path& BenchmarkExe, const std::filesystem::path& OutputDir)
	{
		const std::string BenchmarkExeText = BenchmarkExe.string();
		const std::string OutputDirText = OutputDir.string();
#if defined(_WIN32)
		std::vector<char*> Args;
		Args.push_back(const_cast<char*>(BenchmarkExeText.c_str()));
		Args.push_back(const_cast<char*>("--runs=1"));
		Args.push_back(const_cast<char*>("--iterations=128"));
		Args.push_back(const_cast<char*>("--input-count=64"));
		Args.push_back(const_cast<char*>("--warmup-runs=1"));
		Args.push_back(const_cast<char*>("--inner-repeats=2"));
		const std::string OutputArg = "--output-dir=" + OutputDirText;
		Args.push_back(const_cast<char*>(OutputArg.c_str()));
		Args.push_back(nullptr);
		return _spawnv(_P_WAIT, BenchmarkExeText.c_str(), Args.data());
#else
		const std::string Command =
			"\"" + BenchmarkExeText + "\" --runs=1 --iterations=128 --input-count=64 --warmup-runs=1 --inner-repeats=2 --output-dir=\"" + OutputDirText + "\"";
		return std::system(Command.c_str());
#endif
	}
}

int main()
{
	const BenchConfig DefaultConfig{};
	RequireEqual(DefaultConfig.InputCount, 4096, "benchmark input count matches the compatibility contract");
	RequireEqual(DefaultConfig.Runs, 10, "benchmark run count matches the compatibility contract");
	RequireEqual(DefaultConfig.WarmupRuns, 2, "benchmark warmup count matches the compatibility contract");
	RequireEqual(DefaultConfig.InnerRepeats, 4, "benchmark inner repeat count matches the compatibility contract");
	Require(IsWithinPerfBudget(DefaultConfig), "benchmark default config remains within the standalone perf budget policy");
	BenchConfig overBudget = DefaultConfig;
	overBudget.Runs = 11;
	Require(!IsWithinPerfBudget(overBudget), "benchmark perf budget rejects runs above the standalone policy");
	BenchConfig tunedBudget = DefaultConfig;
	tunedBudget.Iterations = 128;
	tunedBudget.Runs = 2;
	tunedBudget.WarmupRuns = 1;
	tunedBudget.InnerRepeats = 2;
	Require(IsWithinPerfBudget(tunedBudget), "benchmark perf budget accepts reduced workload within the standalone policy");

	BenchConfig baseline{};
	baseline.Iterations = 128;
	baseline.Runs = 2;
	baseline.WarmupRuns = 1;
	baseline.InnerRepeats = 2;
	BenchConfig tuned = baseline;
	tuned.WarmupRuns = 2;
	tuned.InnerRepeats = 4;
	std::uint64_t baselineChecksum = 0;
	std::uint64_t tunedChecksum = 0;
	RunSyntheticPhaseSamples(baseline, baselineChecksum);
	RunSyntheticPhaseSamples(tuned, tunedChecksum);
	RequireEqual(tunedChecksum, baselineChecksum, "phase checksum stays stable when warmup/repeat tuning changes");

	BenchConfig timed{};
	timed.Iterations = 8;
	timed.Runs = 1;
	timed.WarmupRuns = 2;
	timed.InnerRepeats = 4;
	std::int32_t invocationCount = 0;
	std::uint64_t optimizationSink = 0;
	const auto timedResult = RunTimedFixedOnlyBench(
		timed,
		[&]() -> std::uint64_t
		{
			++invocationCount;
			return static_cast<std::uint64_t>(invocationCount * 100 + 7);
		},
		optimizationSink);
	Require(timedResult.Seconds >= 0.0, "timed fixed-only helper records non-negative sample duration");
	RequireEqual(invocationCount, (timed.WarmupRuns * timed.InnerRepeats) + timed.InnerRepeats, "timed fixed-only helper executes warmup and measured repeats");
	RequireEqual(timedResult.Checksum, static_cast<std::uint64_t>(1207), "timed fixed-only helper exports final measured repeat checksum");
	Require(optimizationSink != 0, "timed fixed-only helper keeps measured work observable");

	BenchConfig postTiming{};
	postTiming.Iterations = 4;
	postTiming.Runs = 1;
	postTiming.WarmupRuns = 1;
	postTiming.InnerRepeats = 3;
	invocationCount = 0;
	optimizationSink = 0;
	const auto postTimingResult = RunTimedFixedOnlyBench(
		postTiming,
		[&]() -> std::uint64_t
		{
			++invocationCount;
			return static_cast<std::uint64_t>(invocationCount * 10 + 3);
		},
		optimizationSink);
	std::uint64_t expectedSink = 0;
	for (std::int32_t invocation = 1; invocation <= invocationCount; ++invocation)
	{
		expectedSink = MixFixedOnlyBenchValue(expectedSink, static_cast<std::uint64_t>(invocation * 10 + 3));
	}
	expectedSink = MixFixedOnlyBenchValue(0, expectedSink);
	RequireEqual(invocationCount, (postTiming.WarmupRuns * postTiming.InnerRepeats) + postTiming.InnerRepeats, "post-timing helper executes all invocations");
	RequireEqual(postTimingResult.Checksum, static_cast<std::uint64_t>(63), "post-timing helper exports final measured checksum");
	RequireEqual(optimizationSink, expectedSink, "post-timing helper consumes sink after timing");

	BenchConfig largeRepeat{};
	largeRepeat.Iterations = 2;
	largeRepeat.Runs = 1;
	largeRepeat.WarmupRuns = 1;
	largeRepeat.InnerRepeats = 9;
	invocationCount = 0;
	optimizationSink = 0;
	const auto largeRepeatResult = RunTimedFixedOnlyBench(
		largeRepeat,
		[&]() -> std::uint64_t
		{
			++invocationCount;
			return static_cast<std::uint64_t>(invocationCount * 5 + 1);
		},
		optimizationSink);
	RequireEqual(invocationCount, (largeRepeat.WarmupRuns * largeRepeat.InnerRepeats) + largeRepeat.InnerRepeats, "fixed-only helper supports large repeat counts");
	RequireEqual(largeRepeatResult.Checksum, static_cast<std::uint64_t>(91), "fixed-only helper exports final checksum for large repeat counts");
	Require(FinalizeFixedOnlyBenchSink(optimizationSink) != 0, "fixed-only helper preserves sink semantics for large repeat counts");

	BenchConfig phase{};
	phase.Iterations = 128;
	phase.Runs = 2;
	phase.WarmupRuns = 2;
	phase.InnerRepeats = 4;
	std::uint64_t checksum = 0;
	std::uint64_t observedSink = 0;
	const std::vector<double> samples = RunSyntheticPhaseSamples(phase, checksum, &observedSink);
	RequireEqual(samples.size(), static_cast<size_t>(phase.Runs), "phase benchmark produces one sample per run");
	Require(FinalizeFixedOnlyBenchSink(observedSink) != 0, "phase benchmark keeps caller-observed sink non-zero");
	Require(checksum != 0, "phase benchmark exports non-zero measured checksum");

	const std::filesystem::path benchmarkExe = std::filesystem::path(FIXEDPOINT_BENCHMARK_EXECUTABLE);
	const std::filesystem::path outputDir = benchmarkExe.parent_path() / "benchmark-contract-output";
	Require(std::filesystem::exists(benchmarkExe), "benchmark executable exists for report contract audit");
	std::filesystem::remove_all(outputDir);
	const int commandResult = RunBenchmarkForContractAudit(benchmarkExe, outputDir);
	RequireEqual(commandResult, 0, "benchmark executable runs for report contract audit");
	const std::filesystem::path reportPath = outputDir / "fixedpoint-benchmark-latest.md";
	Require(std::filesystem::exists(reportPath), "benchmark report is written for contract audit");
	const std::string report = ReadFileText(reportPath);
	Require(report.find("- project: `") != std::string::npos, "report keeps project metadata key");
	Require(report.find("- build_config: `") != std::string::npos, "report keeps build_config metadata key");
	Require(report.find("- platform: `") != std::string::npos, "report keeps platform metadata key");
	Require(report.find("- benchmark_contract: `fixedpoint-default-v1`") != std::string::npos, "report keeps benchmark contract metadata key");
	Require(report.find("Generated by FixedPointBenchmark at `") != std::string::npos, "report keeps generated-by summary line");
	Require(report.find("## Raw Settings") != std::string::npos, "report keeps raw settings section");
	Require(report.find("- same_frac: `Q16,Q16`") != std::string::npos, "report keeps same frac raw setting");
	Require(report.find("- mixed_add_mul: `Q24,Q16`") != std::string::npos, "report keeps mixed add/mul raw setting");
	Require(report.find("- mixed_div: `Q16,Q10`") != std::string::npos, "report keeps mixed div raw setting");
	Require(report.find("## Binary Results (Same FracBits)") != std::string::npos, "report keeps same-frac section title");
	Require(report.find("## Binary Results (Mixed FracBits)") != std::string::npos, "report keeps mixed-frac section title");
	Require(report.find("## Unary/Trig Results") != std::string::npos, "report keeps unary/trig section title");
	Require(report.find("## Fixed-Only Reference") != std::string::npos, "report keeps fixed-only reference section title");
	Require(report.find("| same/cmp_eq |") != std::string::npos, "report keeps same compare per-run labels");
	Require(report.find("| mixed/cmp_eq |") != std::string::npos, "report keeps mixed compare per-run labels");
	Require(report.find("| phase/rad |") != std::string::npos, "report includes phase per-run detail labels");
	Require(report.find("| phase/deg |") != std::string::npos, "report includes phase per-run detail labels");
	Require(report.find("| Operation | run | fixed mean(s) |") != std::string::npos, "report keeps phase per-run detail table header");
	Require(report.find("- fixed_only_ref_deg_phase: `") != std::string::npos, "report keeps deg phase checksum key");
	Require(report.find("- fixed_only_ref_rad_phase: `") != std::string::npos, "report keeps rad phase checksum key");
	return FailedChecks == 0 ? 0 : 1;
}
