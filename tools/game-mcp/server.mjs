// Dependency-free MCP stdio bridge. stdout is reserved for JSON-RPC messages.
import http from 'node:http';
import readline from 'node:readline';
import { pathToFileURL } from 'node:url';

const directions = ['up', 'down', 'left', 'right'];
const actions = ['start_supper_demo', 'share_harvest', 'demo_next_day', 'leave_demo', 'interact', 'journal', 'relationships', 'farm', 'rest', 'call', 'next_character', 'faster_time', 'rain', 'postfx',
  'choice_1', 'choice_2', 'choice_3', 'choice_4', 'choice_5', 'choice_6', 'choice_7', 'cancel'];
const sections = ['supper', 'all', 'player', 'ui', 'life', 'npcs', 'towns', 'monsters', 'events'];
const schema = (properties, required = []) => ({ type: 'object', properties, required, additionalProperties: false });
export const tools = [
  {
    name: 'game_get_state',
    description: 'Read the running monthly life game (updated every 500 ms). life includes online-only time, daily relationship caps, adaptation, settlement/return, prior characters, inherited choices and natural-death memorials. Stable NPC role IDs have distinct personIds after succession. Events contain recent observations; life histories are persisted.',
    inputSchema: schema({ section: { type: 'string', enum: sections, default: 'all' } }),
    annotations: { readOnlyHint: true, openWorldHint: false },
  },
  {
    name: 'game_move',
    description: 'Hold a movement direction for 1–2000 wall-clock milliseconds through normal collision and gameplay rules. Dialogues can block movement. Returns a command receipt and latest state; completed means input dispatched, not guaranteed displacement. Do not retry after a timeout: inspect game_command_status using the receipt first.',
    inputSchema: schema({ direction: { type: 'string', enum: directions },
      duration_ms: { type: 'integer', minimum: 1, maximum: 2000, default: 300 } }, ['direction']),
    annotations: { readOnlyHint: false, destructiveHint: false, idempotentHint: false, openWorldHint: false },
  },
  {
    name: 'game_action',
    description: 'From the title, start_supper_demo opens an isolated harvest preset. share_harvest donates the ripe crop. demo_next_day advances a presentation day. Follow ui.navigation to the kitchen and interact at the door and table. leave_demo returns to the title. Send a life-game input. interact talks/advances dialogue. NPC social menu choices 1/2/3 are greeting/listening/harvest sharing, and 4 opens small requests. relationships opens the biography journal; farm/rest require proximity to the town plot/bench. faster_time cycles 1/10/30x while actively playing; conversations pause time. next_character opens a confirmation after settlement/return, and choice_1 confirms a ten-year transition that ages residents and previous characters. call reopens the month result. cancel closes panels but cannot dismiss a required result call. Changes auto-save. No reset, arbitrary code, or direct stat editing. Never retry uncertain commands.',
    inputSchema: schema({ action: { type: 'string', enum: actions } }, ['action']),
    annotations: { readOnlyHint: false, destructiveHint: true, idempotentHint: false, openWorldHint: false },
  },
  {
    name: 'game_command_status',
    description: 'Inspect a command receipt in its original game session. queued/running are not success; completed only confirms input processing. expired may include partial movement. Old receipts eventually expire from bounded history.',
    inputSchema: schema({ id: { type: 'integer', minimum: 1 }, session_id: { type: 'string', minLength: 1 } }, ['id', 'session_id']),
    annotations: { readOnlyHint: true, openWorldHint: false },
  },
];

export function createBridge(port = Number(process.env.GAME_MONITOR_PORT || 8765)) {
  if (!Number.isInteger(port) || port < 1 || port > 65535) throw new Error('Invalid GAME_MONITOR_PORT');
  function request(path, body) {
    return new Promise((resolve, reject) => {
      const req = http.request({ hostname: '127.0.0.1', port, path,
        method: body === undefined ? 'GET' : 'POST', agent: false,
        headers: body === undefined ? {} : { 'Content-Type': 'text/plain',
          'Content-Length': Buffer.byteLength(body), 'X-Game-Control': '1' } }, res => {
        let size = 0;
        const chunks = [];
        res.on('data', chunk => {
          size += chunk.length;
          if (size > 4 * 1024 * 1024) { res.destroy(new Error('Game response exceeds 4 MiB')); return; }
          chunks.push(chunk);
        });
        res.on('error', reject);
        res.on('end', () => {
          const text = Buffer.concat(chunks).toString('utf8');
          if (res.statusCode < 200 || res.statusCode >= 300) {
            reject(new Error(`Game HTTP ${res.statusCode}: ${text.slice(0, 300)}`)); return;
          }
          try { resolve(JSON.parse(text)); } catch { reject(new Error('Invalid JSON from game')); }
        });
      });
      req.setTimeout(1500, () => req.destroy(new Error('Game request timed out')));
      req.on('error', error => reject(new Error(`Cannot reach game on 127.0.0.1:${port}: ${error.message}`)));
      req.end(body);
    });
  }
  async function state() {
    const value = await request('/api/state');
    if (value.type !== 'snapshot') throw new Error('Game has not published its first snapshot yet');
    return value;
  }
  async function status(id, session) {
    const receipt = await request(`/api/commands/${id}`);
    if (receipt.sessionId !== session) throw new Error('Game session changed; receipt belongs to a previous run');
    return receipt;
  }
  async function send(body) {
    // A lost POST response is ambiguous: never retry a mutation automatically.
    let receipt;
    try { receipt = await request('/api/commands', body); }
    catch (error) { throw new Error(`${error.message}. Submission outcome may be unknown; do not automatically retry.`); }
    const deadline = Date.now() + 6500;
    while (['queued', 'running'].includes(receipt.status) && Date.now() < deadline) {
      await new Promise(resolve => setTimeout(resolve, 80));
      try { receipt = await status(receipt.id, receipt.sessionId); }
      catch (error) { return { receipt, error: error.message, outcomeUnknown: true }; }
    }
    let snapshot;
    try { snapshot = await state(); }
    catch (error) { return { receipt, error: error.message, outcomeUnknown: receipt.status !== 'completed' }; }
    if (snapshot.sessionId !== receipt.sessionId) {
      return { receipt, error: 'Game restarted after command; snapshot omitted', outcomeUnknown: true };
    }
    return { receipt, state: snapshot, outcomeUnknown: ['queued', 'running'].includes(receipt.status) };
  }
  async function call(name, args = {}) {
    const tool = tools.find(item => item.name === name);
    if (!tool) throw new Error(`Unknown tool: ${name}`);
    if (!args || typeof args !== 'object' || Array.isArray(args)) throw new Error('Arguments must be an object');
    if (Object.keys(args).some(key => !(key in tool.inputSchema.properties))) throw new Error('Unknown argument');
    if (name === 'game_get_state') {
      const section = args.section ?? 'all';
      if (!sections.includes(section)) throw new Error('Invalid section');
      const snapshot = await state();
      if (section === 'all') return snapshot;
      return { sessionId: snapshot.sessionId, epoch: snapshot.epoch, sequence: snapshot.sequence,
        timestamp: snapshot.timestamp, currentTownId: snapshot.currentTownId, [section]: snapshot[section],
        ...(section === 'events' ? { retention: snapshot.retention } : {}) };
    }
    if (name === 'game_command_status') {
      if (!Number.isSafeInteger(args.id) || args.id < 1 || typeof args.session_id !== 'string' || !args.session_id) {
        throw new Error('Positive integer id and session_id are required');
      }
      return status(args.id, args.session_id);
    }
    // Fail before mutation on old game builds lacking the command protocol.
    const snapshot = await state();
    if (snapshot.capabilities?.control !== 'queued-input-v1') throw new Error('Rebuild and run the game with MCP control support');
    if (name === 'game_move') {
      const duration = args.duration_ms ?? 300;
      if (!directions.includes(args.direction) || !Number.isInteger(duration) || duration < 1 || duration > 2000) {
        throw new Error('direction must be up/down/left/right; duration_ms must be 1–2000');
      }
      return send(`move ${args.direction} ${duration}`);
    }
    if (!actions.includes(args.action)) throw new Error('Invalid action');
    return send(`action ${args.action}`);
  }
  return { call };
}

export function createProtocol(bridge) {
  let initialized = false;
  return async message => {
    if (!message || typeof message !== 'object' || Array.isArray(message) || message.jsonrpc !== '2.0' ||
        typeof message.method !== 'string') {
      return { jsonrpc: '2.0', id: null, error: { code: -32600, message: 'Invalid Request' } };
    }
    if (!Object.hasOwn(message, 'id')) return null;
    const { id, method } = message;
    const params = message.params ?? {};
    const result = value => ({ jsonrpc: '2.0', id, result: value });
    const error = (code, text) => ({ jsonrpc: '2.0', id, error: { code, message: text } });
    if (!params || typeof params !== 'object' || Array.isArray(params)) return error(-32602, 'Invalid params');
    if (method === 'initialize') {
      initialized = true;
      return result({ protocolVersion: '2025-06-18', capabilities: { tools: { listChanged: false } },
        serverInfo: { name: 'simplegame-mcp', version: '1.0.0' },
        instructions: 'SimpleGame must be running. Inspect ui and state before acting. Submit mutations sequentially. Completed confirms input delivery, not a guaranteed gameplay effect. Never retry an uncertain mutation without checking its receipt. Saving may occur through normal game progression.' });
    }
    if (method === 'ping') return result({});
    if (!initialized) return error(-32000, 'Initialize first');
    if (method === 'tools/list') return result({ tools });
    if (method !== 'tools/call') return error(-32601, 'Method not found');
    if (typeof params.name !== 'string' || !tools.some(tool => tool.name === params.name)) return error(-32602, 'Unknown tool');
    try {
      const data = await bridge.call(params.name, params.arguments ?? {});
      const isError = Boolean(data.error || data.outcomeUnknown ||
        (data.receipt && data.receipt.status !== 'completed') || ['expired', 'rejected'].includes(data.status));
      return result({ content: [{ type: 'text', text: JSON.stringify(data) }], isError });
    } catch (failure) {
      return result({ content: [{ type: 'text', text: failure.message }], isError: true });
    }
  };
}

async function main() {
  const dispatch = createProtocol(createBridge());
  const input = readline.createInterface({ input: process.stdin, crlfDelay: Infinity });
  for await (const line of input) {
    let response;
    try { response = await dispatch(JSON.parse(line)); }
    catch { response = { jsonrpc: '2.0', id: null, error: { code: -32700, message: 'Parse error' } }; }
    if (response) process.stdout.write(`${JSON.stringify(response)}\n`);
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  main().catch(error => { process.stderr.write(`${error.message}\n`); process.exitCode = 1; });
}
