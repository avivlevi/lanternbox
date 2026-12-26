// Does a film run smoothly? swiftc -O tools/smoothfilm.swift -o build/smoothfilm; build/smoothfilm FILM.mp4 [second]: its frame times, and pictures that stand still or nearly so in the middle of movement
import AVFoundation
let a = AVURLAsset(url: URL(fileURLWithPath: CommandLine.arguments[1])), t = a.tracks(withMediaType: .video)[0]
let r = try! AVAssetReader(asset: a), o = AVAssetReaderTrackOutput(track: t, outputSettings: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange])
r.add(o); r.startReading()
var was: [UInt8] = [], n = 0, last = -1.0, still: [Double] = [], gaps: [String: Int] = [:], runs = 0, D: [Double] = []
while let s = o.copyNextSampleBuffer(), let b = CMSampleBufferGetImageBuffer(s) {
  CVPixelBufferLockBaseAddress(b, .readOnly); let w = CVPixelBufferGetWidthOfPlane(b, 0), h = CVPixelBufferGetHeightOfPlane(b, 0), l = CVPixelBufferGetBytesPerRowOfPlane(b, 0), p = CVPixelBufferGetBaseAddressOfPlane(b, 0)!.assumingMemoryBound(to: UInt8.self)
  var v: [UInt8] = []; v.reserveCapacity(w * h / 36); for y in stride(from: 0, to: h, by: 6) { for x in stride(from: 0, to: w, by: 6) { v.append(p[y * l + x]) } }
  CVPixelBufferUnlockBaseAddress(b, .readOnly)
  let at = CMTimeGetSeconds(CMSampleBufferGetPresentationTimeStamp(s)); if last >= 0 { gaps[String(format: "%.2f", (at - last) * 1000), default: 0] += 1 }; last = at
  if n > 0 { var d = 0; for i in 0..<v.count { d += abs(Int(v[i]) - Int(was[i])) }; let m = Double(d) / Double(v.count); D.append(m); if m < 0.02 { still.append(at) } } else { D.append(0) }
  was = v; n += 1
}
print(CommandLine.arguments[1].split(separator: "/").last!, "\(t.naturalSize.width)x\(t.naturalSize.height)", n, "pictures", String(format: "%.1f s %.1f fps %.1f Mbit", last, t.nominalFrameRate, t.estimatedDataRate / 1e6), "gaps ms", gaps.sorted { $0.value > $1.value }.prefix(5).map { "\($0.key):\($0.value)" })
var hit: [String] = []; for i in 8..<max(9, D.count - 8) { let w = (D[(i-8)..<i] + D[(i+1)...(i+7)]).sorted(), m = w[7]; if m > 1.5 && w[3] > 0.6 * m && w[10] < 1.5 * m && D[i] < 0.45 * m { hit.append(String(format: "%.2f", Double(i) / 60)) } }
print("  hitches:", hit.count, hit.prefix(40).joined(separator: " "))
// a repeated picture in the middle of movement
var rep: [String] = []; for i in 2..<max(3, D.count - 2) where D[i] < 0.25 * min(D[i-1], D[i+1]) && min(D[i-1], D[i+1]) > 0.3 { rep.append(String(format: "%.2f", Double(i) / 60)) }
print("  repeated in movement:", rep.count, rep.prefix(40).joined(separator: " "))
if CommandLine.arguments.count > 2 { let f = Int(Double(CommandLine.arguments[2])! * 60); print("  ", D[f..<min(D.count, f + 60)].map { String(format: "%.1f", $0) }.joined(separator: " ")) }
