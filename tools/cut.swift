// Puts the trailer together: cut LIST OUT.mp4 [SCORE.wav]   (tools/trailer.sh films the pieces and makes the score; HD_RATE = bits a second, HD_W = width)
// A line of the list, fields between |:   kind | file | from (seconds) | how long | second file | settings
//   clip   a piece as it is            wipe   the second file (the original's picture) goes over into the first
//   show   the piece in a frame, with room for words (style under) beneath it; win=1 makes the frame a window of a computer
//   black  nothing, for words          phone  pictures (png, + between them) shown as phones on the blurred second file
//   settings: f= seconds this piece overlaps the one in front of it, flash= it comes in through white light, vol= its own sound, old= the sound of a wipe's second file,
//   z=1,1.1 the picture grows from one size to the other around x= y= (0..1 from the top left), bars=0,1 the black bars of a cinema, dark= 0..1
// A line that starts with + puts words on the piece above it:   + style | from | how long | words | x y r
//   title and big in the middle, low at the bottom, feat (NAME~a sentence) there too, small under the middle, ring a light circle around something on the screen with its words above it
import AVFoundation
import AppKit
import CoreImage

let env = ProcessInfo.processInfo.environment
// The game makes 59.73 pictures a second and the film shows 60. Going by the clock would show one picture twice every four seconds, a visible
// hitch in a long pan; so every picture is shown once and the piece runs half a percent faster.
let GAME = 59.7275
let W = 1920, H = 1080, FPS = 60.0, RATE = 48000, outW = Int(env["HD_W"] ?? "") ?? 1920, outH = outW * 9 / 16
struct Cue { var style = "", from = 0.0, long = 0.0, words = "", at: [Double] = [] }
struct Piece {
  var kind = "", file = "", from = 0.0, long = 0.0, other = "", set: [String: String] = [:], cues: [Cue] = []
  func num(_ k: String, _ d: Double) -> Double { Double(set[k] ?? "") ?? d }
  func pair(_ k: String, _ d: Double) -> (Double, Double) { let v = (set[k] ?? "").split(separator: ",").compactMap { Double($0) }; return v.isEmpty ? (d, d) : (v[0], v.last!) }
}
var pieces: [Piece] = []
for l in try! String(contentsOfFile: CommandLine.arguments[1], encoding: .utf8).split(separator: "\n") where !l.hasPrefix("#") {
  var f = l.split(separator: "|", omittingEmptySubsequences: false).map { $0.trimmingCharacters(in: .whitespaces) }
  if f.count < 4 { continue }; while f.count < 6 { f.append("") }
  if f[0].hasPrefix("+") {
    pieces[pieces.count - 1].cues.append(Cue(style: f[0].dropFirst().trimmingCharacters(in: .whitespaces), from: Double(f[1])!, long: Double(f[2])!, words: f[3], at: f[4].split(separator: " ").compactMap { Double($0) }))
  } else {
    var p = Piece(kind: f[0], file: f[1], from: Double(f[2])!, long: Double(f[3])!, other: f[4])
    for s in f[5].split(separator: " ") { let v = s.split(separator: "="); p.set[String(v[0])] = String(v[1]) }
    pieces.append(p)
  }
}
let fonts = ["Lato-Bold", "Lato-Regular"].map { n -> String in CTFontManagerRegisterFontsForURL(URL(fileURLWithPath: "fonts/\(n).ttf") as CFURL, .process, nil); return n }
let rgb = CGColorSpace(name: CGColorSpace.sRGB)!, ci = CIContext()
func color(_ r: Double, _ g: Double, _ b: Double, _ a: Double = 1) -> CGColor { CGColor(colorSpace: rgb, components: [r, g, b, a])! }

/// The pictures of a film one after the other, by the time they are wanted.
final class Film {
  let out: AVAssetReaderTrackOutput, reader: AVAssetReader
  var now: CGImage?, next: (CGImage, Double)?, start: Double
  init(_ path: String, _ from: Double) {
    let a = AVURLAsset(url: URL(fileURLWithPath: path))
    reader = try! AVAssetReader(asset: a)
    out = AVAssetReaderTrackOutput(track: a.tracks(withMediaType: .video)[0], outputSettings: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA])
    reader.timeRange = CMTimeRange(start: CMTime(seconds: from * FPS / GAME, preferredTimescale: 600000), duration: .positiveInfinity)
    reader.add(out); reader.startReading(); start = from; step(); now = next?.0
  }
  func step() {
    guard let s = out.copyNextSampleBuffer(), let b = CMSampleBufferGetImageBuffer(s) else { next = nil; return }
    let i = CIImage(cvPixelBuffer: b); next = (ci.createCGImage(i, from: i.extent)!, (CMTimeGetSeconds(CMSampleBufferGetPresentationTimeStamp(s)) * GAME).rounded() / FPS - start)
  }
  func at(_ t: Double) -> CGImage? { while let n = next, n.1 <= t + 1e-4 { now = n.0; step() }; return now }
}
func sound(_ path: String, _ from: Double, _ long: Double) -> [Float] {
  let a = AVURLAsset(url: URL(fileURLWithPath: path)); guard let t = a.tracks(withMediaType: .audio).first else { return [] }
  let r = try! AVAssetReader(asset: a), o = AVAssetReaderTrackOutput(track: t, outputSettings: [AVFormatIDKey: kAudioFormatLinearPCM, AVSampleRateKey: RATE, AVNumberOfChannelsKey: 2, AVLinearPCMBitDepthKey: 32, AVLinearPCMIsFloatKey: true, AVLinearPCMIsNonInterleaved: false])
  r.timeRange = CMTimeRange(start: CMTime(seconds: from, preferredTimescale: 48000), duration: CMTime(seconds: long, preferredTimescale: 48000))
  r.add(o); r.startReading(); var v: [Float] = []
  while let s = o.copyNextSampleBuffer(), let b = CMSampleBufferGetDataBuffer(s) { let n = CMBlockBufferGetDataLength(b); var x = [Float](repeating: 0, count: n / 4); CMBlockBufferCopyDataBytes(b, atOffset: 0, dataLength: n, destination: &x); v += x }
  return v
}
func line(_ s: String, _ size: Double, _ bold: Bool, _ c: CGColor) -> CTLine {
  CTLineCreateWithAttributedString(NSAttributedString(string: s, attributes: [.font: CTFontCreateWithName(fonts[bold ? 0 : 1] as CFString, size, nil), NSAttributedString.Key(kCTForegroundColorAttributeName as String): c]))
}
func width(_ l: CTLine) -> Double { CTLineGetTypographicBounds(l, nil, nil, nil) }
func ease(_ x: Double) -> Double { let q = min(1, max(0, x)); return q * q * (3 - 2 * q) }
/// words that come slowly out of the light: the letters move apart a little while they stand there
func say(_ g: CGContext, _ s: String, _ x: Double, _ y: Double, _ size: Double, _ apart: Double, _ bold: Bool, _ a: Double, _ glow: Double, _ c: CGColor = color(1, 1, 1)) {
  let l = CTLineCreateWithAttributedString(NSAttributedString(string: s, attributes: [.font: CTFontCreateWithName(fonts[bold ? 0 : 1] as CFString, size, nil), .kern: apart, NSAttributedString.Key(kCTForegroundColorAttributeName as String): c]))
  g.saveGState(); g.setAlpha(a); g.textPosition = CGPoint(x: x - (width(l) - apart) / 2, y: y)
  g.setShadow(offset: .zero, blur: 14 + 46 * glow, color: glow > 0 ? color(0.55, 0.85, 1, 0.9) : color(0, 0, 0, 0.9)); CTLineDraw(l, g)
  if glow > 0 { g.textPosition = CGPoint(x: x - (width(l) - apart) / 2, y: y); g.setShadow(offset: .zero, blur: 12, color: color(1, 1, 1, 0.7 * glow)); CTLineDraw(l, g) }
  g.restoreGState()
}
func shade(_ g: CGContext, _ a: Double) {
  g.saveGState(); g.setAlpha(a * 0.75); g.drawLinearGradient(CGGradient(colorsSpace: rgb, colors: [color(0, 0, 0, 1), color(0, 0, 0, 0)] as CFArray, locations: [0, 1])!, start: .zero, end: CGPoint(x: 0, y: 420), options: []); g.restoreGState()
}
func cue(_ g: CGContext, _ c: Cue, _ t: Double, _ bar: Double) {
  let u = t - c.from; if u <= 0 || u >= c.long { return }
  let quick = c.style == "ring" || c.style == "feat" || c.style == "under", a = ease(u / (quick ? 0.35 : 0.9)) * ease((c.long - u) / (quick ? 0.35 : 0.7)), q = u / c.long, mid = Double(W) / 2, new = 1 - ease(u / 1.6)
  switch c.style {
  case "title": say(g, c.words, mid, 545, 170, 34 + 14 * q, true, a, 0.45 + 0.55 * new)
  case "big": say(g, c.words, mid, 512, 84, 5 + 5 * q, true, a, 0.25 + 0.75 * new)
  case "small": say(g, c.words, mid + (c.at.first ?? 0), c.at.count > 1 ? c.at[1] : 440, 42, 3 + 2 * q, false, a, 0, color(0.80, 0.90, 0.95))
  case "feat":   // NAME~one sentence: what is being shown, in the same place every time
    let w = c.words.components(separatedBy: "~"), x = c.at.first ?? mid, b = max(96, bar + 40), up = 26 * (1 - ease(u / 0.5))
    shade(g, a); say(g, w[0], x, b + 62 - up, 72, 7, true, a, 0.35); if w.count > 1 { say(g, w[1], x, b - up, 40, 1, false, a, 0) }
  case "under":
    let w = c.words.components(separatedBy: "~"); say(g, w[0], mid, 108, 66, 7, true, a, 0.35); if w.count > 1 { say(g, w[1], mid, 48, 38, 1, false, a, 0) }
  case "low":   // on a soft shade, so it can be read on any picture
    let x = c.at.first ?? mid
    shade(g, a)
    say(g, c.words, x, max(110, bar + 58), 66, 4 + 4 * q, true, a, 0.15 + 0.6 * new)
  case "ring":
    shade(g, a); let x = c.at[0], y = Double(H) - c.at[1], r = c.at[2], beat = (u * 1.1).truncatingRemainder(dividingBy: 1), w = c.words.components(separatedBy: "~")
    g.saveGState(); g.setAlpha(a); g.setShadow(offset: .zero, blur: 26, color: color(0.45, 0.95, 1, 1)); g.setLineWidth(6); g.setStrokeColor(color(1, 1, 1, 0.95)); let k = r * (1 + 0.5 * (1 - ease(u / 0.5))); g.strokeEllipse(in: CGRect(x: x - k, y: y - k, width: 2 * k, height: 2 * k))
    g.setLineWidth(4); g.setStrokeColor(color(0.6, 1, 1, 0.7 * (1 - beat))); let o = r * (1 + 0.35 * beat); g.strokeEllipse(in: CGRect(x: x - o, y: y - o, width: 2 * o, height: 2 * o)); g.restoreGState()
    let tx = c.at.count > 3 ? c.at[3] : x, up = c.at.count > 4 ? Double(H) - c.at[4] : y + r + 74
    say(g, w[0], tx, up, 78, 8, true, a, 0.5); if w.count > 1 { say(g, w[1], tx, up - 50, 40, 1, false, a, 0) }
  default: break
  }
}
func soft(_ i: CGImage) -> CGImage {
  let c = CIImage(cgImage: i), b = c.clampedToExtent().applyingGaussianBlur(sigma: 26)
    .applyingFilter("CIColorMatrix", parameters: ["inputRVector": CIVector(x: 0.30), "inputGVector": CIVector(x: 0, y: 0.32), "inputBVector": CIVector(x: 0, y: 0, z: 0.38)])
  return ci.createCGImage(b, from: c.extent)!
}
let full = CGRect(x: 0, y: 0, width: W, height: H)
final class Player {
  let p: Piece; var a: Film?, b: Film?, back: CGImage?, screens: [CGImage] = []
  init(_ p: Piece) {
    self.p = p
    if p.kind == "clip" || p.kind == "wipe" || p.kind == "show" { a = Film(p.file, p.from) }
    if p.kind == "wipe" { b = Film(p.other, p.from) }
    if p.kind == "phone" { back = soft(Film(p.other, 0).now!); screens = p.file.split(separator: "+").map { NSBitmapImageRep(data: try! Data(contentsOf: URL(fileURLWithPath: String($0))))!.cgImage! } }
  }
  func draw(_ g: CGContext, _ t: Double) {
    g.interpolationQuality = .high; let q = t / p.long
    let (z0, z1) = p.pair("z", 1), z = z0 + (z1 - z0) * ease(q), cx = p.num("x", 0.5) * Double(W), cy = (1 - p.num("y", 0.5)) * Double(H)
    let place = CGRect(x: cx - cx * z, y: cy - cy * z, width: Double(W) * z, height: Double(H) * z)
    if p.kind == "black" { g.setFillColor(color(0, 0, 0)); g.fill(full) }
    if p.kind == "show", let i = a?.at(t) {
      if back == nil { back = soft(i) }
      let e = ease(t / 0.6), k = 0.76 + 0.02 * e, r = CGRect(x: Double(W) * (1 - k) / 2, y: Double(H) * (1 - k) - 44, width: Double(W) * k, height: Double(H) * k), shape = CGPath(roundedRect: r, cornerWidth: 30, cornerHeight: 30, transform: nil)
      g.draw(back!, in: full); g.saveGState(); g.setShadow(offset: CGSize(width: 0, height: -14), blur: 44, color: color(0, 0, 0, 0.7)); g.addPath(shape); g.setFillColor(color(0, 0, 0)); g.fillPath(); g.restoreGState()
      g.saveGState(); g.addPath(shape); g.clip(); g.draw(i, in: r); g.restoreGState()
      if p.num("win", 0) > 0 {   // a bar on top with a name, of no system in particular
        let bar = CGRect(x: r.minX, y: r.maxY - 46, width: r.width, height: 46)
        g.saveGState(); g.addPath(shape); g.clip(); g.setFillColor(color(0.10, 0.13, 0.17)); g.fill(bar); g.restoreGState(); say(g, "Lanternbox", bar.midX, bar.minY + 14, 24, 0.5, false, 1, 0)
      }
      g.addPath(shape); g.setLineWidth(3); g.setStrokeColor(color(0.5, 0.9, 1, 0.55)); g.strokePath()
    } else if let i = a?.at(t) { g.draw(i, in: place) }
    if let i = b?.at(t) {   // a line of light goes over the original, and behind it is the new picture
      let e = ease((t - p.num("at", 3.4)) / 2.6), x = (Double(W) + 700) * e - 350
      g.saveGState(); g.clip(to: CGRect(x: x, y: 0, width: Double(W) + 400, height: Double(H))); g.draw(i, in: place); g.restoreGState()
      if e > 0 && e < 1 {
        let c = [color(0.7, 0.95, 1, 0), color(1, 1, 1, 0.95), color(1, 0.97, 0.85, 0.35), color(1, 0.95, 0.8, 0)] as CFArray
        g.saveGState(); g.setBlendMode(.plusLighter); g.drawLinearGradient(CGGradient(colorsSpace: rgb, colors: c, locations: [0, 0.45, 0.6, 1])!, start: CGPoint(x: x + 150, y: 0), end: CGPoint(x: x - 330, y: 0), options: []); g.restoreGState()
      }
    }
    if p.kind == "phone", let i = back { g.draw(i, in: full) }
    let dark = p.num("dark", 0); if dark > 0 { g.setFillColor(color(0, 0, 0, dark)); g.fill(full) }
    if p.kind == "phone" {   // the screens beside each other, all to the same scale
      let gap = 90.0, room = 720.0, k = min(room / Double(screens.map { $0.height }.max()!), (Double(W) - 200 - gap * Double(screens.count - 1)) / Double(screens.map { $0.width }.reduce(0, +)))
      var x = (Double(W) - (screens.map { Double($0.width) * k }.reduce(0, +) + gap * Double(screens.count - 1))) / 2
      for (n, s) in screens.enumerated() {
        let q = min(1, max(0, (t - 0.2 - 0.45 * Double(n)) / 1.1)), e = 1 - pow(1 - q, 3), r = CGRect(x: x, y: 250 + (room - Double(s.height) * k) / 2 - 60 * (1 - e), width: Double(s.width) * k, height: Double(s.height) * k)
        g.saveGState(); g.setAlpha(e); g.setShadow(offset: CGSize(width: 0, height: -14), blur: 40, color: color(0, 0, 0, 0.6))
        g.addPath(CGPath(roundedRect: r.insetBy(dx: -14, dy: -14), cornerWidth: 50, cornerHeight: 50, transform: nil)); g.setFillColor(color(0.03, 0.03, 0.04)); g.fillPath(); g.setShadow(offset: .zero, blur: 0, color: nil)
        g.addPath(CGPath(roundedRect: r, cornerWidth: 38, cornerHeight: 38, transform: nil)); g.clip(); g.draw(s, in: r); g.restoreGState()
        x += Double(s.width) * k + gap
      }
    }
    if p.kind == "clip" || p.kind == "wipe" {   // darker towards the corners, like through a lens
      g.drawRadialGradient(CGGradient(colorsSpace: rgb, colors: [color(0, 0, 0, 0), color(0, 0, 0, 0.42)] as CFArray, locations: [0.55, 1])!, startCenter: CGPoint(x: W / 2, y: H / 2), startRadius: 0, endCenter: CGPoint(x: W / 2, y: H / 2), endRadius: 1130, options: [])
    }
    let (b0, b1) = p.pair("bars", 0), bar = 132 * (b0 + (b1 - b0) * ease(t / 1.2))
    if bar > 0 { g.setFillColor(color(0, 0, 0)); g.fill(CGRect(x: 0, y: 0, width: Double(W), height: bar)); g.fill(CGRect(x: 0, y: Double(H) - bar, width: Double(W), height: bar)) }
    for c in p.cues { cue(g, c, t, bar) }
  }
}
// a piece begins while the one in front of it still goes on
var starts: [Double] = [], total = 0.0
for (n, p) in pieces.enumerated() { starts.append(n == 0 ? 0 : total - p.num("f", 0.6)); total = starts[n] + p.long }
let out = URL(fileURLWithPath: CommandLine.arguments[2]); try? FileManager.default.removeItem(at: out)
var mix = [Float](repeating: 0, count: Int(total * Double(RATE)) * 2 + 8)
for (n, p) in pieces.enumerated() where p.kind == "clip" || p.kind == "wipe" || p.kind == "show" {
  let vol = p.num("vol", 1); if vol <= 0 { continue }
  let s = sound(p.file, p.from, p.long), o = Int(starts[n] * Double(RATE)) * 2, c = s.count / 2, fi = Double(RATE) * max(0.02, p.num("f", 0.6)), fo = Double(RATE) * max(0.02, n + 1 < pieces.count ? pieces[n + 1].num("f", 0.6) : 1.5)
  for i in 0..<c { let g = Float(vol * min(1, Double(i) / fi) * min(1, Double(c - i) / fo)); for k in 0..<2 where o + i * 2 + k < mix.count { mix[o + i * 2 + k] += s[i * 2 + k] * g } }
}
for (n, p) in pieces.enumerated() where p.kind == "wipe" && p.num("old", 1) > 0 {   // the original's tune, until the light goes over it
  let s = sound(p.other, p.from, p.long), o = Int(starts[n] * Double(RATE)) * 2, gone = p.num("at", 3.4) + 0.3
  for i in 0..<s.count / 2 { let t = Double(i) / Double(RATE), g = Float(0.9 * ease(t / 0.8) * ease((gone + 1.3 - t) / 1.3)); if g <= 0 { if t > 1 { break }; continue }; for k in 0..<2 where o + i * 2 + k < mix.count { mix[o + i * 2 + k] += s[i * 2 + k] * g } }
}
if CommandLine.arguments.count > 3 { for (i, v) in sound(CommandLine.arguments[3], 0, total).enumerated() where i < mix.count { mix[i] += v } }
let peak = mix.map { abs($0) }.max() ?? 0
for i in mix.indices { let v = mix[i]; mix[i] = abs(v) < 0.7 ? v : (v < 0 ? -1 : 1) * (0.7 + 0.25 * tanh((abs(v) - 0.7) / 0.25)) }   // the loudest moments are rounded off, not cut
let wr = try! AVAssetWriter(outputURL: out, fileType: .mp4)
wr.shouldOptimizeForNetworkUse = true
let vi = AVAssetWriterInput(mediaType: .video, outputSettings: [AVVideoCodecKey: AVVideoCodecType.h264, AVVideoWidthKey: outW, AVVideoHeightKey: outH, AVVideoCompressionPropertiesKey: [AVVideoAverageBitRateKey: Int(ProcessInfo.processInfo.environment["HD_RATE"] ?? "") ?? 14_000_000, AVVideoProfileLevelKey: AVVideoProfileLevelH264HighAutoLevel, AVVideoExpectedSourceFrameRateKey: 60]])
let ai = AVAssetWriterInput(mediaType: .audio, outputSettings: [AVFormatIDKey: kAudioFormatMPEG4AAC, AVSampleRateKey: RATE, AVNumberOfChannelsKey: 2, AVEncoderBitRateKey: 192000])
let ad = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: vi, sourcePixelBufferAttributes: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA, kCVPixelBufferWidthKey as String: outW, kCVPixelBufferHeightKey as String: outH, kCVPixelBufferCGBitmapContextCompatibilityKey as String: true])
vi.expectsMediaDataInRealTime = true; ai.expectsMediaDataInRealTime = true   // otherwise each waits for the other for ever
wr.add(vi); wr.add(ai); wr.startWriting(); wr.startSession(atSourceTime: .zero)
var fmt: CMAudioFormatDescription?
var d = AudioStreamBasicDescription(mSampleRate: Float64(RATE), mFormatID: kAudioFormatLinearPCM, mFormatFlags: kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked, mBytesPerPacket: 8, mFramesPerPacket: 1, mBytesPerFrame: 8, mChannelsPerFrame: 2, mBitsPerChannel: 32, mReserved: 0)
CMAudioFormatDescriptionCreate(allocator: nil, asbd: &d, layoutSize: 0, layout: nil, magicCookieSize: 0, magicCookie: nil, extensions: nil, formatDescriptionOut: &fmt)
var heard = 0
func hear(until: Int) {   // sound and picture go in side by side
  while heard < until {
    let n = min(4800, until - heard); var b: CMBlockBuffer?, s: CMSampleBuffer?
    CMBlockBufferCreateWithMemoryBlock(allocator: nil, memoryBlock: nil, blockLength: n * 8, blockAllocator: nil, customBlockSource: nil, offsetToData: 0, dataLength: n * 8, flags: kCMBlockBufferAssureMemoryNowFlag, blockBufferOut: &b)
    mix.withUnsafeBytes { _ = CMBlockBufferReplaceDataBytes(with: $0.baseAddress! + heard * 8, blockBuffer: b!, offsetIntoDestination: 0, dataLength: n * 8) }
    CMAudioSampleBufferCreateReadyWithPacketDescriptions(allocator: nil, dataBuffer: b!, formatDescription: fmt!, sampleCount: n, presentationTimeStamp: CMTime(value: Int64(heard), timescale: Int32(RATE)), packetDescriptions: nil, sampleBufferOut: &s)
    while !ai.isReadyForMoreMediaData { usleep(1000) }
    ai.append(s!); heard += n
  }
}
var live: [Int: Player] = [:]
let frames = Int(total * FPS)
for f in 0..<frames { autoreleasepool {
  let t = Double(f) / FPS; var b: CVPixelBuffer?
  CVPixelBufferPoolCreatePixelBuffer(nil, ad.pixelBufferPool!, &b); CVPixelBufferLockBaseAddress(b!, [])
  let g = CGContext(data: CVPixelBufferGetBaseAddress(b!), width: outW, height: outH, bitsPerComponent: 8, bytesPerRow: CVPixelBufferGetBytesPerRow(b!), space: rgb, bitmapInfo: CGImageAlphaInfo.premultipliedFirst.rawValue | CGBitmapInfo.byteOrder32Little.rawValue)!
  g.scaleBy(x: Double(outW) / Double(W), y: Double(outW) / Double(W)); g.setFillColor(color(0, 0, 0)); g.fill(full)
  for (n, p) in pieces.enumerated() {
    let u = t - starts[n]; if u < 0 || u >= p.long { live[n] = nil; continue }
    if live[n] == nil { live[n] = Player(p) }
    let f = p.num("f", 0.6), over = n > 0 && u < f   // only while two pieces lie on each other is the slow way needed
    if over { g.saveGState(); g.setAlpha(ease(u / f)); g.beginTransparencyLayer(auxiliaryInfo: nil) }
    live[n]!.draw(g, u)
    if over { g.endTransparencyLayer(); g.restoreGState() }
  }
  for (n, p) in pieces.enumerated() { let w = p.num("flash", 0), u = t - starts[n]; if w > 0 && u > -0.12 && u < w { g.setFillColor(color(1, 1, 1, u < 0 ? 1 + u / 0.12 : pow(1 - u / w, 2))); g.fill(full) } }
  let end = min(1, (total - t) / 1.6); if end < 1 { g.setFillColor(color(0, 0, 0, 1 - end)); g.fill(full) }
  CVPixelBufferUnlockBaseAddress(b!, [])
  while !vi.isReadyForMoreMediaData { usleep(1000) }
  ad.append(b!, withPresentationTime: CMTime(value: Int64(f), timescale: Int32(FPS))); hear(until: min(mix.count / 2, (f + 30) * RATE / Int(FPS)))
} }
vi.markAsFinished(); ai.markAsFinished()
let done = DispatchSemaphore(value: 0); wr.finishWriting { done.signal() }; done.wait()
print(String(format: "%.1f s, %d pictures, loudest %.2f, %@", total, frames, peak, wr.error?.localizedDescription ?? "ok"))
