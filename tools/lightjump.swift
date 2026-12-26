// Does the light jump in a film?   swiftc -O tools/lightjump.swift -o build/lightjump && build/lightjump FILM.mp4...
// Every picture is cut into blocks. A slow fade changes a block by nearly the same amount from picture to picture; when the light jumps, many blocks
// change at one moment by much more than just before and just after. A picture where that happens to more than 6 of 100 blocks more than usual is named.
import AVFoundation
let B = 24, FEW = 6.0
func middle(_ v: [Double]) -> Double { v.sorted()[v.count / 2] }
func blocks(_ path: String) -> [[Double]] {
  let a = AVURLAsset(url: URL(fileURLWithPath: path)), r = try! AVAssetReader(asset: a)
  let o = AVAssetReaderTrackOutput(track: a.tracks(withMediaType: .video)[0], outputSettings: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange])
  r.add(o); r.startReading(); var all: [[Double]] = []
  while let s = o.copyNextSampleBuffer(), let p = CMSampleBufferGetImageBuffer(s) {
    CVPixelBufferLockBaseAddress(p, .readOnly); let q = CVPixelBufferGetBaseAddressOfPlane(p, 0)!.assumingMemoryBound(to: UInt8.self), row = CVPixelBufferGetBytesPerRowOfPlane(p, 0)
    var now: [Double] = []
    for y in 0..<CVPixelBufferGetHeight(p) / B { for x in 0..<CVPixelBufferGetWidth(p) / B {
      var c = 0; for b in stride(from: 0, to: B, by: 3) { for e in stride(from: 0, to: B, by: 3) { c += Int(q[(y * B + b) * row + x * B + e]) } }; now.append(Double(c) / 64) } }
    CVPixelBufferUnlockBaseAddress(p, .readOnly); all.append(now)
  }
  return all
}
for path in CommandLine.arguments.dropFirst() {
  let p = blocks(path); var odd = [Double](repeating: 0, count: p.count), named: [String] = []
  for i in 4..<max(4, p.count - 3) {
    var n = 0
    for k in 0..<p[i].count { let d = (i - 3...i + 3).map { p[$0][k] - p[$0 - 1][k] }; if abs(d[3] - middle(d)) > 1.2 { n += 1 } }
    odd[i] = 100 * Double(n) / Double(p[i].count)
  }
  for i in 8..<max(8, p.count - 8) { let more = odd[i] - middle(Array(odd[(i - 8)...(i + 8)])); if more > FEW { named.append(String(format: "%.2f(+%.0f)", Double(i) / 59.73, more)) } }
  print(path, "pictures \(p.count), jumps \(named.count)", named.prefix(20).joined(separator: " "))
}
