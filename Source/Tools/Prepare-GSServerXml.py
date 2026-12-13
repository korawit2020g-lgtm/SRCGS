"""Adapt supplied EP9 XML to the GS server readers, preserving original copies.

No server is started and no database connection is made. Credential values are
never printed or included in the change report.
"""
from pathlib import Path
from datetime import datetime
import copy
import hashlib
import json
import re
import shutil
import xml.etree.ElementTree as ET

ROOT = Path(r'D:\srcgs\CFGEP9')
CFG = ROOT / 'cfg'
INTEGRATION = ROOT / 'IntegrationCache' / 'cfg' / 'CacheServer.xml'
NAMES = ['AgentServer', 'CacheServer', 'FieldServer', 'LoginServer', 'SessionServer']


def read_xml(path):
    return ET.parse(path, parser=ET.XMLParser(target=ET.TreeBuilder(insert_comments=True)))


def write_xml(tree, path):
    ET.indent(tree, space='  ')
    path.parent.mkdir(parents=True, exist_ok=True)
    tree.write(path, encoding='utf-8', xml_declaration=True)


def deduplicate(root):
    seen = set()
    for child in list(root):
        if not isinstance(child.tag, str) or child.tag in {'CHANNEL', 'AGENT_SERVER_LIST'}:
            continue
        if child.tag in seen:
            root.remove(child)
        seen.add(child.tag)


def main():
    if INTEGRATION.exists():
        raise SystemExit('Prepared IntegrationCache already exists; no files were overwritten.')
    trees = {name: read_xml(CFG / (name + '.xml')) for name in NAMES}
    roots = {name: tree.getroot() for name, tree in trees.items()}
    if any(root.tag != 'RAN_SERVER' for root in roots.values()):
        raise SystemExit('Unexpected XML root')
    integration = copy.deepcopy(trees['CacheServer'])
    ir = integration.getroot()
    ar, fr, sr, cr = (roots[n] for n in ['AgentServer', 'FieldServer', 'SessionServer', 'CacheServer'])
    if cr.findtext('SERVER_TYPE') != '10':
        raise SystemExit('Expected supplied Integration Cache configuration')

    # The supplied USER_DB endpoints/catalog agree. Use the already encrypted
    # Agent account value rather than inventing credentials or storing plaintext.
    session_id = sr.find('USER_DB/ID')
    agent_id = ar.findtext('USER_DB/ID') or ''
    if not re.fullmatch(r'(?:[0-9A-Fa-f]{16})+', agent_id):
        raise SystemExit('Agent USER_DB account is not in the expected encoded format')
    if any(sr.findtext('USER_DB/' + key) != ar.findtext('USER_DB/' + key)
           for key in ['DATA_SOURCE', 'CATALOG']):
        raise SystemExit('Session and Agent USER_DB endpoints differ; account needs explicit mapping')
    session_id.text = agent_id
    session_id_index = list(sr.find('USER_DB')).index(session_id)
    sr.find('USER_DB').insert(session_id_index, ET.Comment(
        ' GS: encrypted ID copied from AgentServer USER_DB. Replace using GS String Encrypt when changing the account. '))

    for entry in ar.findall('AGENT_SERVER_LIST/AGENT_SERVER'):
        entry.set('NAME', entry.get('NAME') or 'AgentServer')
        entry.set('IP', ar.findtext('SERVER_IP'))
        entry.set('PORT', ar.findtext('SERVICE_PORT'))
    if not ar.findall('AGENT_SERVER_LIST/AGENT_SERVER'):
        raise SystemExit('Missing Agent server list')
    for channel in ar.findall('CHANNEL'):
        for entry in channel.findall('FIELD'):
            if (channel.get('NUMBER') == fr.findtext('SERVER_CHANNEL') and
                    entry.get('NUMBER') == fr.findtext('SERVER_FIELD')):
                entry.set('PRIVATE_IP', fr.findtext('SERVER_IP'))
                entry.set('PORT', fr.findtext('SERVICE_PORT'))

    # One CacheServer.exe reads one fixed filename. The second process therefore
    # requires an independent EXE directory and its own cfg/CacheServer.xml.
    cr.find('SERVER_TYPE').text = '6'
    cr.find('SERVICE_PORT').text = ar.find('CACHE_SERVER').get('PORT')
    cr.find('SERVER_IP').text = ar.find('CACHE_SERVER').get('IP')
    cr.find('CONTROL_PORT').text = '6502'
    cr.insert(0, ET.Comment(' GS regular Cache: type 6. Integration Cache has its own directory. '))
    ir.insert(0, ET.Comment(' GS Integration Cache: type 10. Run from a separate EXE directory. '))
    for r in (ar, fr):
        r.find('CACHE_SERVER').set('IP', cr.findtext('SERVER_IP'))
        r.find('CACHE_SERVER').set('PORT', cr.findtext('SERVICE_PORT'))
    fr.find('INTEGRATION_CACHE_SERVER').set('IP', ir.findtext('SERVER_IP'))
    fr.find('INTEGRATION_CACHE_SERVER').set('PORT', ir.findtext('SERVICE_PORT'))
    fr.find('AGENT_SERVER').set('IP', ar.findtext('SERVER_IP'))
    for r in (ar, fr, cr, ir, roots['LoginServer']):
        r.find('SESSION_SERVER').set('IP', sr.findtext('SERVER_IP'))
        r.find('SESSION_SERVER').set('PORT', sr.findtext('SERVICE_PORT'))
    if (sr.findtext('SERVER_IP'), sr.findtext('CONTROL_PORT')) == (
            fr.findtext('SERVER_IP'), fr.findtext('CONTROL_PORT')):
        fr.find('CONTROL_PORT').text = '6004'
        fr.insert(0, ET.Comment(' GS: control port 6004 avoids SessionServer control port 6003. '))
    for r in list(roots.values()) + [ir]:
        deduplicate(r)
        for db in r:
            if isinstance(db.tag, str) and db.tag.endswith('_DB'):
                for key in ('ID', 'PASSWORD'):
                    value = db.findtext(key) or ''
                    if not re.fullmatch(r'(?:[0-9A-Fa-f]{16})+', value):
                        raise SystemExit('Invalid encoded credential format: ' + db.tag + '/' + key)
        for key in ('SERVER_TYPE', 'SERVICE_PROVIDER', 'SERVICE_PORT', 'CONTROL_PORT'):
            int(r.findtext(key))

    # Check layout/relationships in memory before touching the supplied XML.
    all_roots = list(roots.values()) + [ir]
    endpoints = [(r.findtext('SERVER_IP'), r.findtext(key))
                 for r in all_roots for key in ('SERVICE_PORT', 'CONTROL_PORT')]
    if len(endpoints) != len(set(endpoints)):
        raise SystemExit('Duplicate listener endpoint remains')
    for entry in ar.findall('AGENT_SERVER_LIST/AGENT_SERVER'):
        if any(not entry.get(key) for key in ('NUMBER', 'NAME', 'IP', 'PORT')):
            raise SystemExit('Incomplete Agent registration')
        if not 0 <= int(entry.get('NUMBER')) < 10:
            raise SystemExit('Agent index outside GS limits')
    for channel in ar.findall('CHANNEL'):
        if not 0 <= int(channel.get('NUMBER')) < 10:
            raise SystemExit('Channel index outside GS limits')
        for entry in channel.findall('FIELD'):
            if any(not entry.get(key) for key in ('NUMBER', 'NAME', 'PUBLIC_IP', 'PRIVATE_IP', 'PORT', 'CREATE_INSTANCE_LAND')):
                raise SystemExit('Incomplete Field registration')
            if not 0 <= int(entry.get('NUMBER')) < 10:
                raise SystemExit('Field index outside GS limits')

    stamp = datetime.now().strftime('%Y%m%d-%H%M%S')
    backup = ROOT / 'Backups' / (stamp + '-before-gs-xml')
    backup.mkdir(parents=True)
    before = {}
    for name in NAMES:
        source = CFG / (name + '.xml')
        before[name] = hashlib.sha256(source.read_bytes()).hexdigest()
        shutil.copy2(source, backup / source.name)
        if hashlib.sha256((backup / source.name).read_bytes()).hexdigest() != before[name]:
            raise SystemExit('Original backup content mismatch')
    for name, tree in trees.items():
        write_xml(tree, CFG / (name + '.xml'))
    write_xml(integration, INTEGRATION)

    changes = [
        'Session USER_DB/ID uses the existing encoded Agent USER_DB account value',
        'Agent registration has NAME/IP/PORT; local Field endpoint matches FieldServer.xml',
        'Main CacheServer.xml is regular type 6, service port 7105, control port 6502',
        'Integration Cache keeps type 10, service port 7106, control port 6503 in its own directory',
        'Field control port is 6004 to avoid the Session control listener',
        'First THREAD/FPS values retained; duplicate entries removed',
    ]
    report = {'created': datetime.now().isoformat(), 'backup': str(backup),
              'source_original_hashes': before, 'changes': changes,
              'files': {str(CFG / (n + '.xml')): hashlib.sha256((CFG / (n + '.xml')).read_bytes()).hexdigest() for n in NAMES},
              'integration_config': str(INTEGRATION), 'server_started': False,
              'database_connection_checked': False, 'auth_configuration_created': False}
    report['files'][str(INTEGRATION)] = hashlib.sha256(INTEGRATION.read_bytes()).hexdigest()
    (ROOT / ('GS-XML-Changes-' + stamp + '.json')).write_text(json.dumps(report, indent=2), encoding='utf-8')
    print('Prepared 5 main XML files and 1 separate Integration Cache XML.')
    print('Original backup:', backup)
    print('Database and server runtime values must be adjusted on the server machine.')


if __name__ == '__main__':
    main()
