#pragma once
#ifndef SPOT_ANALYSIS_H
#define SPOT_ANALYSIS_H

// Robust analysis of a focal spot (or an out-of-focus ring) in a 16-bit image.
//
//  - Background and noise: median and MAD of a band along the image border.
//  - Signal: pixels above background + k*noise that have at least one signal
//    neighbour, so isolated hot pixels are ignored.
//  - Centroid and width: intensity-weighted second moments (ISO 11146 style),
//    refined iteratively inside a window of +/- 1.5 x D4sigma around the centroid.
//  - FWHM: outermost half-maximum crossings (sub-pixel) of a 3 px wide cut
//    through the centroid, inside that window.
//  - Encircled energy: fraction of the spot's signal inside a circle around the
//    centroid; HEW = diameter holding 50 %, EE80 = diameter holding 80 %.
//
// All positions are in image pixels with pixel i covering [i, i + 1).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <string>
#include <thread>
#include <vector>

namespace SpotAnalysis
{
	struct Result
	{
		bool valid{};
		std::string status{};                ///< why the result is invalid, or a warning

		double background{}, noise{};        ///< counts (median, 1.4826 * MAD)
		double centroidX{}, centroidY{};
		double sigmaX{}, sigmaY{}, covarianceXY{};
		double d4SigmaX{}, d4SigmaY{};       ///< second-moment widths (4 sigma)
		double d4SigmaMajor{}, d4SigmaMinor{}, angleDeg{}, ellipticity{};

		bool fwhmXValid{}, fwhmYValid{};
		double fwhmX{}, fwhmY{};
		double fwhmXLeft{}, fwhmXRight{};    ///< half-maximum crossings (image x)
		double fwhmYTop{}, fwhmYBottom{};    ///< half-maximum crossings (image y)

		double peak{};                       ///< background-subtracted 3x3 mean maximum
		double peakRaw{};                    ///< highest raw value of a signal pixel
		double integrated{};                 ///< counts above background in the window
		double snr{};                        ///< peak / noise
		int saturatedPixels{};

		double hew{}, ee80{};                ///< encircled-energy diameters (50 %, 80 %)
		double windowHalfSize{};             ///< integration window: centroid +/- this

		// Data for plots
		int profileXStart{}, profileYStart{};
		std::vector<float> profileX{}, profileY{}; ///< background-subtracted cuts
		std::vector<float> encircledEnergy{};      ///< EE at radius (i + 1) * eeRadiusStep, 0..1
		double eeRadiusStep{};
	};

	namespace Detail
	{
		struct Moments
		{
			double w{}, wx{}, wy{}, wxx{}, wyy{}, wxy{};
			void Add(const Moments& o) { w += o.w; wx += o.wx; wy += o.wy; wxx += o.wxx; wyy += o.wyy; wxy += o.wxy; }
		};

		/// Runs fn(rowBegin, rowEnd, threadIndex) over [y0, y1) split between threads
		template<typename Fn>
		inline void ParallelRows(int y0, int y1, size_t workPerRow, Fn&& fn)
		{
			const int rows = y1 - y0;
			if (rows <= 0) return;
			const size_t work = static_cast<size_t>(rows) * workPerRow;
			unsigned threads = work < 400'000 ? 1u : std::clamp(std::thread::hardware_concurrency(), 1u, 16u);
			threads = std::min<unsigned>(threads, static_cast<unsigned>(rows));
			if (threads == 1)
			{
				fn(y0, y1, 0u);
				return;
			}
			const int chunk = (rows + static_cast<int>(threads) - 1) / static_cast<int>(threads);
			std::vector<std::thread> pool;
			pool.reserve(threads);
			for (unsigned t = 0; t < threads; ++t)
			{
				const int b = y0 + static_cast<int>(t) * chunk, e = std::min(y1, b + chunk);
				if (b >= e) break;
				pool.emplace_back([&fn, b, e, t]() { fn(b, e, t); });
			}
			for (auto& th : pool) th.join();
		}

		/// Number of threads ParallelRows may use (for per-thread accumulators)
		inline unsigned MaxThreads() { return std::clamp(std::thread::hardware_concurrency(), 1u, 16u); }

		/// Signal pixel: above the threshold and not isolated (a neighbour is above it too)
		inline bool IsSignal(const uint16_t* data, int W, int H, int x, int y, double threshold)
		{
			const size_t i = static_cast<size_t>(y) * W + x;
			if (data[i] <= threshold) return false;
			return (x > 0 && data[i - 1] > threshold) || (x + 1 < W && data[i + 1] > threshold) ||
				(y > 0 && data[i - W] > threshold) || (y + 1 < H && data[i + W] > threshold);
		}

		/// Moments of signal pixels inside [x0, x1) x [y0, y1), relative to (ox, oy)
		inline Moments SignalMoments(const uint16_t* data, int W, int H, int x0, int y0, int x1, int y1,
			double threshold, double background, double ox, double oy)
		{
			std::vector<Moments> parts(MaxThreads());
			ParallelRows(y0, y1, static_cast<size_t>(x1 - x0), [&](int rb, int re, unsigned t)
				{
					Moments m{};
					for (int y = rb; y < re; ++y)
					{
						const double dy = y + 0.5 - oy;
						for (int x = x0; x < x1; ++x)
						{
							if (!IsSignal(data, W, H, x, y, threshold)) continue;
							const double w = data[static_cast<size_t>(y) * W + x] - background;
							const double dx = x + 0.5 - ox;
							m.w += w; m.wx += w * dx; m.wy += w * dy;
							m.wxx += w * dx * dx; m.wyy += w * dy * dy; m.wxy += w * dx * dy;
						}
					}
					parts[t].Add(m);
				});
			Moments total{};
			for (const auto& p : parts) total.Add(p);
			return total;
		}

		/// Outermost half-maximum crossings of a profile; returns false if not found inside it
		inline bool HalfMaxCrossings(const std::vector<float>& p, double& left, double& right, double& maxValue)
		{
			if (p.size() < 3) return false;
			const auto it = std::max_element(p.begin(), p.end());
			maxValue = *it;
			if (maxValue <= 0.0) return false;
			const double half = maxValue / 2.0;

			size_t i = 0;
			while (i < p.size() && p[i] < half) ++i;
			if (i == 0 || i >= p.size()) return false;
			left = (i - 1) + (half - p[i - 1]) / std::max(1e-9, double(p[i]) - p[i - 1]) + 0.5;

			size_t j = p.size() - 1;
			while (j > 0 && p[j] < half) --j;
			if (j + 1 >= p.size() || j == 0) return false;
			right = j + (p[j] - half) / std::max(1e-9, double(p[j]) - p[j + 1]) + 0.5;
			return right > left;
		}
	}

	/// saturationLevel: raw value at which a pixel counts as saturated (4095, 65535, ...)
	inline Result Analyze(const uint16_t* data, int W, int H, unsigned saturationLevel)
	{
		using namespace Detail;
		Result r{};
		if (!data || W < 8 || H < 8)
		{
			r.status = "No image";
			return r;
		}

		// --- Background and noise from a band along the border (sampled, at most ~250k values)
		{
			const int band = std::clamp(std::min(W, H) / 16, 4, 200);
			const double borderPixels = 2.0 * band * W + 2.0 * band * (H - 2.0 * band);
			const int stride = std::max(1, static_cast<int>(std::ceil(std::sqrt(borderPixels / 250'000.0))));
			std::vector<uint16_t> samples;
			samples.reserve(static_cast<size_t>(borderPixels / (stride * stride)) + 16);
			for (int y = 0; y < H; y += stride)
			{
				const bool topOrBottom = y < band || y >= H - band;
				const uint16_t* row = data + static_cast<size_t>(y) * W;
				if (topOrBottom)
					for (int x = 0; x < W; x += stride) samples.push_back(row[x]);
				else
				{
					for (int x = 0; x < band; x += stride) samples.push_back(row[x]);
					for (int x = W - band; x < W; x += stride) samples.push_back(row[x]);
				}
			}
			auto mid = samples.begin() + samples.size() / 2;
			std::nth_element(samples.begin(), mid, samples.end());
			r.background = *mid;
			std::vector<float> dev(samples.size());
			for (size_t i = 0; i < samples.size(); ++i) dev[i] = static_cast<float>(std::abs(samples[i] - r.background));
			auto midDev = dev.begin() + dev.size() / 2;
			std::nth_element(dev.begin(), midDev, dev.end());
			r.noise = std::max(0.5, 1.4826 * *midDev);
		}

		// --- Locate the spot: moments of all clear signal (5 sigma) in the image
		const double detectThreshold = r.background + 5.0 * r.noise;
		Moments m = SignalMoments(data, W, H, 0, 0, W, H, detectThreshold, r.background, W / 2.0, H / 2.0);
		if (m.w <= 0.0)
		{
			r.status = "No spot above the background (5 sigma)";
			return r;
		}
		double cx = W / 2.0 + m.wx / m.w, cy = H / 2.0 + m.wy / m.w;
		double sxx = std::max(0.25, m.wxx / m.w - (m.wx / m.w) * (m.wx / m.w));
		double syy = std::max(0.25, m.wyy / m.w - (m.wy / m.w) * (m.wy / m.w));

		// --- Refine inside a window of +/- 1.5 x D4sigma (= 6 sigma) around the centroid
		const double signalThreshold = r.background + 3.0 * r.noise;
		int x0 = 0, y0 = 0, x1 = W, y1 = H;
		double sxy = 0.0;
		for (int iteration = 0; iteration < 6; ++iteration)
		{
			const double half = std::max(8.0, 6.0 * std::sqrt(std::max(sxx, syy)));
			x0 = std::clamp(static_cast<int>(std::floor(cx - half)), 0, W - 1);
			x1 = std::clamp(static_cast<int>(std::ceil(cx + half)), x0 + 1, W);
			y0 = std::clamp(static_cast<int>(std::floor(cy - half)), 0, H - 1);
			y1 = std::clamp(static_cast<int>(std::ceil(cy + half)), y0 + 1, H);
			r.windowHalfSize = half;

			const Moments w = SignalMoments(data, W, H, x0, y0, x1, y1, signalThreshold, r.background, cx, cy);
			if (w.w <= 0.0) break;
			const double dx = w.wx / w.w, dy = w.wy / w.w;
			cx += dx;
			cy += dy;
			sxx = std::max(0.25, w.wxx / w.w - dx * dx);
			syy = std::max(0.25, w.wyy / w.w - dy * dy);
			sxy = w.wxy / w.w - dx * dy;
			if (std::hypot(dx, dy) < 0.05) break;
		}

		r.centroidX = cx;
		r.centroidY = cy;
		r.sigmaX = std::sqrt(sxx);
		r.sigmaY = std::sqrt(syy);
		r.covarianceXY = sxy;
		r.d4SigmaX = 4.0 * r.sigmaX;
		r.d4SigmaY = 4.0 * r.sigmaY;
		{
			const double tr = sxx + syy, diff = std::sqrt((sxx - syy) * (sxx - syy) + 4.0 * sxy * sxy);
			const double l1 = std::max(0.0, (tr + diff) / 2.0), l2 = std::max(0.0, (tr - diff) / 2.0);
			r.d4SigmaMajor = 4.0 * std::sqrt(l1);
			r.d4SigmaMinor = 4.0 * std::sqrt(l2);
			r.ellipticity = r.d4SigmaMajor > 0.0 ? r.d4SigmaMinor / r.d4SigmaMajor : 1.0;
			r.angleDeg = 0.5 * std::atan2(2.0 * sxy, sxx - syy) * 180.0 / 3.14159265358979323846;
		}

		// --- Encircled energy, integrated signal, peaks and saturation inside the window
		{
			const double radius = r.windowHalfSize;
			const double step = std::max(0.25, radius / 4000.0);
			const size_t bins = static_cast<size_t>(std::ceil(radius / step)) + 1;
			const unsigned threads = MaxThreads();
			std::vector<std::vector<double>> binParts(threads, std::vector<double>(bins, 0.0));
			std::vector<double> integratedParts(threads, 0.0), peakRawParts(threads, 0.0), peakParts(threads, 0.0);
			std::vector<int> saturatedParts(threads, 0);

			ParallelRows(y0, y1, static_cast<size_t>(x1 - x0), [&](int rb, int re, unsigned t)
				{
					auto& b = binParts[t];
					double integrated = 0.0, peakRaw = 0.0, peak = 0.0;
					int saturated = 0;
					for (int y = rb; y < re; ++y)
					{
						const uint16_t* row = data + static_cast<size_t>(y) * W;
						const double dy = y + 0.5 - cy;
						for (int x = x0; x < x1; ++x)
						{
							if (row[x] >= saturationLevel && IsSignal(data, W, H, x, y, signalThreshold)) ++saturated;
							if (!IsSignal(data, W, H, x, y, signalThreshold)) continue;
							const double v = row[x] - r.background;
							integrated += v;
							peakRaw = std::max(peakRaw, double(row[x]));

							const double dist = std::hypot(x + 0.5 - cx, dy);
							if (dist < radius) b[static_cast<size_t>(dist / step)] += v;

							// 3x3 mean, robust against single bright pixels
							if (x > 0 && y > 0 && x + 1 < W && y + 1 < H)
							{
								double s = 0.0;
								for (int k = -1; k <= 1; ++k)
								{
									const uint16_t* rr = row + static_cast<ptrdiff_t>(k) * W;
									s += rr[x - 1] + rr[x] + rr[x + 1];
								}
								peak = std::max(peak, s / 9.0 - r.background);
							}
						}
					}
					integratedParts[t] += integrated;
					peakRawParts[t] = std::max(peakRawParts[t], peakRaw);
					peakParts[t] = std::max(peakParts[t], peak);
					saturatedParts[t] += saturated;
				});

			std::vector<double> bin(bins, 0.0);
			for (unsigned t = 0; t < threads; ++t)
			{
				for (size_t i = 0; i < bins; ++i) bin[i] += binParts[t][i];
				r.integrated += integratedParts[t];
				r.peakRaw = std::max(r.peakRaw, peakRawParts[t]);
				r.peak = std::max(r.peak, peakParts[t]);
				r.saturatedPixels += saturatedParts[t];
			}
			r.snr = r.peak / r.noise;

			const double total = std::accumulate(bin.begin(), bin.end(), 0.0);
			if (total > 0.0)
			{
				// Radius at which the cumulative fraction reaches `fraction` (linear within a bin)
				auto radiusAt = [&](double fraction)
					{
						double cum = 0.0;
						for (size_t i = 0; i < bins; ++i)
						{
							const double next = cum + bin[i] / total;
							if (next >= fraction)
								return (i + (fraction - cum) / std::max(1e-12, next - cum)) * step;
							cum = next;
						}
						return bins * step;
					};
				r.hew = 2.0 * radiusAt(0.5);
				r.ee80 = 2.0 * radiusAt(0.8);

				// Curve for plotting, at most ~240 points
				const size_t every = std::max<size_t>(1, bins / 240);
				r.eeRadiusStep = step * every;
				double cum = 0.0;
				for (size_t i = 0; i < bins; ++i)
				{
					cum += bin[i] / total;
					if ((i + 1) % every == 0) r.encircledEnergy.push_back(static_cast<float>(cum));
				}
			}
		}

		// --- FWHM along X and Y: 3 px wide cuts through the centroid, inside the window
		{
			const int row = std::clamp(static_cast<int>(std::floor(cy)), 0, H - 1);
			const int col = std::clamp(static_cast<int>(std::floor(cx)), 0, W - 1);

			auto smooth = [](std::vector<float>& p)
				{
					if (p.size() < 3) return;
					std::vector<float> s(p.size());
					s.front() = p.front();
					s.back() = p.back();
					for (size_t i = 1; i + 1 < p.size(); ++i) s[i] = (p[i - 1] + p[i] + p[i + 1]) / 3.0f;
					p.swap(s);
				};

			r.profileXStart = x0;
			r.profileX.assign(static_cast<size_t>(x1 - x0), 0.0f);
			{
				int n = 0;
				for (int y = std::max(0, row - 1); y <= std::min(H - 1, row + 1); ++y, ++n)
				{
					const uint16_t* p = data + static_cast<size_t>(y) * W;
					for (int x = x0; x < x1; ++x) r.profileX[x - x0] += static_cast<float>(p[x] - r.background);
				}
				for (auto& v : r.profileX) v /= static_cast<float>(n);
				smooth(r.profileX);
			}

			r.profileYStart = y0;
			r.profileY.assign(static_cast<size_t>(y1 - y0), 0.0f);
			{
				const int c0 = std::max(0, col - 1), c1 = std::min(W - 1, col + 1);
				for (int y = y0; y < y1; ++y)
				{
					const uint16_t* p = data + static_cast<size_t>(y) * W;
					float s = 0.0f;
					for (int x = c0; x <= c1; ++x) s += static_cast<float>(p[x] - r.background);
					r.profileY[y - y0] = s / static_cast<float>(c1 - c0 + 1);
				}
				smooth(r.profileY);
			}

			double left{}, right{}, maxValue{};
			const double minPeak = 3.0 * r.noise;
			if (HalfMaxCrossings(r.profileX, left, right, maxValue) && maxValue > minPeak)
			{
				r.fwhmXValid = true;
				r.fwhmXLeft = x0 + left;
				r.fwhmXRight = x0 + right;
				r.fwhmX = right - left;
			}
			if (HalfMaxCrossings(r.profileY, left, right, maxValue) && maxValue > minPeak)
			{
				r.fwhmYValid = true;
				r.fwhmYTop = y0 + left;
				r.fwhmYBottom = y0 + right;
				r.fwhmY = right - left;
			}
		}

		r.valid = true;
		if (r.saturatedPixels > 0)
			r.status = "Saturated pixels: widths may be overestimated";
		else if (r.snr < 10.0)
			r.status = "Low signal-to-noise ratio";
		return r;
	}
}

#endif // SPOT_ANALYSIS_H
