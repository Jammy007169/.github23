# .github23
expense-tracker
import React, { useState, useEffect, useMemo, useRef } from 'react';
import {
  PieChart, Pie, Cell, ResponsiveContainer, LineChart, Line,
  XAxis, YAxis, Tooltip, CartesianGrid, BarChart, Bar
} from 'recharts';
import {
  Wallet, Plus, X, Edit2, Trash2, Calendar as CalIcon,
  BarChart3, List, ChevronLeft, ChevronRight, TrendingUp,
  TrendingDown, Coffee, ShoppingBag, Car, Home, Heart, Gift,
  Briefcase, Utensils, Film, BookOpen, CreditCard, Banknote,
  Smartphone, PiggyBank, Sparkles, ArrowRightLeft, Settings
} from 'lucide-react';

// ====== THEME ======
const STYLES = `
  @import url('https://fonts.googleapis.com/css2?family=Instrument+Serif:ital@0;1&family=Geist:wght@300;400;500;600;700&family=Geist+Mono:wght@400;500;600&family=Noto+Sans+Lao:wght@300;400;500;600;700&family=Noto+Serif+Lao:wght@400;500;600&display=swap');

  :root {
    --cream-base: #FAF6EE;
    --cream-paper: #F3ECDC;
    --cream-deep: #E8DCC4;
    --cream-line: #DCCFB4;
    --ink: #2A2218;
    --ink-soft: #6B5D49;
    --ink-mute: #9A8B73;
    --terracotta: #B85C3C;
    --terracotta-soft: #D9876A;
    --sage: #6B8064;
    --sage-soft: #97AB91;
    --gold: #B89352;
    --plum: #8B5A6B;
    --slate: #5C6B7A;
  }

  .app-root {
    font-family: 'Geist', 'Noto Sans Lao', system-ui, sans-serif;
    background: var(--cream-base);
    color: var(--ink);
    min-height: 100vh;
    background-image:
      radial-gradient(circle at 20% 10%, rgba(184,147,82,0.04) 0%, transparent 50%),
      radial-gradient(circle at 80% 90%, rgba(184,92,60,0.04) 0%, transparent 50%);
  }
  .serif { font-family: 'Instrument Serif', 'Noto Serif Lao', serif; font-weight: 400; letter-spacing: -0.01em; }
  .mono { font-family: 'Geist Mono', 'Noto Sans Lao', monospace; font-variant-numeric: tabular-nums; }

  .paper-card {
    background: var(--cream-paper);
    border: 1px solid var(--cream-line);
    border-radius: 14px;
  }
  .ghost-card {
    background: rgba(243,236,220,0.5);
    border: 1px dashed var(--cream-line);
    border-radius: 14px;
  }
  .btn-primary {
    background: var(--ink);
    color: var(--cream-base);
    border: 1px solid var(--ink);
    transition: all 0.2s;
  }
  .btn-primary:hover { background: #1a140d; transform: translateY(-1px); }
  .btn-ghost {
    background: transparent;
    color: var(--ink);
    border: 1px solid var(--cream-line);
    transition: all 0.2s;
  }
  .btn-ghost:hover { background: var(--cream-paper); border-color: var(--ink-mute); }

  .pill {
    border-radius: 999px;
    border: 1px solid var(--cream-line);
    background: var(--cream-paper);
    transition: all 0.2s;
  }
  .pill-active {
    background: var(--ink);
    color: var(--cream-base);
    border-color: var(--ink);
  }

  .input-field {
    background: var(--cream-base);
    border: 1px solid var(--cream-line);
    border-radius: 10px;
    color: var(--ink);
    font-family: 'Geist', system-ui, sans-serif;
    outline: none;
    transition: border-color 0.2s;
  }
  .input-field:focus { border-color: var(--ink-soft); }

  .heatmap-cell { transition: transform 0.15s; cursor: pointer; }
  .heatmap-cell:hover { transform: scale(1.15); }

  .modal-backdrop {
    background: rgba(42,34,24,0.4);
    backdrop-filter: blur(6px);
  }

  /* Decorative grain */
  .grain::before {
    content: '';
    position: fixed; inset: 0;
    pointer-events: none;
    opacity: 0.025;
    background-image: url("data:image/svg+xml,%3Csvg viewBox='0 0 200 200' xmlns='http://www.w3.org/2000/svg'%3E%3Cfilter id='n'%3E%3CfeTurbulence type='fractalNoise' baseFrequency='0.85' numOctaves='3'/%3E%3C/filter%3E%3Crect width='100%25' height='100%25' filter='url(%23n)'/%3E%3C/svg%3E");
    z-index: 999;
  }

  /* hide scrollbar on horizontal carousels but keep functionality */
  .scroll-x { overflow-x: auto; scrollbar-width: none; }
  .scroll-x::-webkit-scrollbar { display: none; }

  @keyframes slideUp {
    from { opacity: 0; transform: translateY(8px); }
    to { opacity: 1; transform: translateY(0); }
  }
  .fade-in { animation: slideUp 0.3s ease-out; }
`;

// ====== CURRENCY ======
const CURRENCIES = {
  LAK: { symbol: '₭', name: 'ກີບ', rate: 0.0016 },  // 1 LAK = ~0.0016 THB
  THB: { symbol: '฿', name: 'ບາດ', rate: 1 },       // base unit
  CNY: { symbol: '¥', name: '元', rate: 4.85 },
  USD: { symbol: '$', name: 'USD', rate: 35.5 },
};

const toBaseTHB = (amount, currency) => amount * (CURRENCIES[currency]?.rate || 1);
const fmtMoney = (amount, currency = 'LAK') => {
  const c = CURRENCIES[currency];
  const formatted = Math.abs(amount).toLocaleString('en-US', {
    minimumFractionDigits: currency === 'LAK' ? 0 : 2,
    maximumFractionDigits: currency === 'LAK' ? 0 : 2,
  });
  return `${c?.symbol || ''}${formatted}`;
};

// Format value to display in user's primary currency (LAK)
const fmtPrimary = (thbAmount) => {
  const lak = thbAmount / CURRENCIES.LAK.rate;
  return fmtMoney(lak, 'LAK');
};

// ====== CATEGORIES & ICONS ======
const ICONS = {
  Utensils, Coffee, ShoppingBag, Car, Home, Heart, Film, BookOpen,
  Briefcase, Gift, CreditCard, Banknote, Smartphone, PiggyBank, Wallet
};

const DEFAULT_CATEGORIES = [
  { id: 'food',    name: 'ອາຫານ',      icon: 'Utensils',   color: '#D87C5A', keywords: ['ເຂົ້າ','ກິນ','ອາຫານ','ຮ້ານ','starbucks','7-11','seven','cafe','ກາເຟ','ເຝີ','ສົ້ມຕຳ','ປີ້ງໄກ່','ລາບ'] },
  { id: 'coffee',  name: 'ກາເຟ',       icon: 'Coffee',     color: '#A0826D', keywords: ['ກາເຟ','coffee','latte','espresso','americano'] },
  { id: 'trans',   name: 'ການເດີນທາງ', icon: 'Car',        color: '#7A8A6E', keywords: ['taxi','grab','loca','ນ້ຳມັນ','ລົດ','ຕຸກໆ','ສອງແຖວ','ລົດເມ'] },
  { id: 'shop',    name: 'ຊື້ຂອງ',     icon: 'ShoppingBag',color: '#B89352', keywords: ['ຊື້','shopee','lazada','mall','tiktok','ຕະຫຼາດ'] },
  { id: 'enter',   name: 'ບັນເທີງ',    icon: 'Film',       color: '#8B5A6B', keywords: ['netflix','spotify','ໜັງ','ເກມ','steam','youtube'] },
  { id: 'home',    name: 'ບ້ານ',       icon: 'Home',       color: '#5C6B7A', keywords: ['ຄ່ານ້ຳ','ຄ່າໄຟ','ຄ່າເຊົ່າ','rent','internet','wifi'] },
  { id: 'health',  name: 'ສຸຂະພາບ',    icon: 'Heart',      color: '#B85C3C', keywords: ['ຢາ','ໝໍ','ໂຮງໝໍ','clinic','hospital'] },
  { id: 'study',   name: 'ການສຶກສາ',   icon: 'BookOpen',   color: '#6B8064', keywords: ['ປຶ້ມ','course','udemy','ຮຽນ','book'] },
  { id: 'salary',  name: 'ເງິນເດືອນ',   icon: 'Briefcase',  color: '#6B8064', keywords: ['ເງິນເດືອນ','salary','ໂບນັດ','bonus'] },
  { id: 'gift',    name: 'ຂອງຂວັນ',    icon: 'Gift',       color: '#8B5A6B', keywords: ['ຂອງຂວັນ','present','gift'] },
  { id: 'other',   name: 'ອື່ນໆ',       icon: 'Sparkles',   color: '#9A8B73', keywords: [] },
];

const autoCategorize = (description, categories) => {
  const text = description.toLowerCase().trim();
  if (!text) return 'other';
  for (const cat of categories) {
    for (const kw of cat.keywords) {
      if (text.includes(kw.toLowerCase())) return cat.id;
    }
  }
  return 'other';
};

// ====== DEFAULT DATA ======
const WALLET_TYPES = [
  { id: 'cash',   name: 'ເງິນສົດ',     icon: 'Banknote',  color: '#7A8A6E' },
  { id: 'bank',   name: 'ທະນາຄານ',    icon: 'PiggyBank', color: '#5C6B7A' },
  { id: 'credit', name: 'ບັດເຄຣດິດ',   icon: 'CreditCard',color: '#B85C3C' },
  { id: 'ewallet',name: 'E-Wallet',    icon: 'Smartphone',color: '#B89352' },
];

const DEFAULT_WALLETS = [
  { id: 'w1', name: 'ເງິນສົດໃນກະເປົາ', type: 'cash', currency: 'LAK', balance: 500000,   color: '#7A8A6E', icon: 'Banknote' },
  { id: 'w2', name: 'ບັນຊີທະນາຄານ',     type: 'bank', currency: 'LAK', balance: 5000000,  color: '#5C6B7A', icon: 'PiggyBank' },
];

const DEFAULT_TEMPLATES = [
  { id: 't1', label: 'ກາເຟຕອນເຊົ້າ',  amount: 15000, type: 'expense', categoryId: 'coffee', icon: 'Coffee' },
  { id: 't2', label: 'ເຂົ້າທ່ຽງ',       amount: 25000, type: 'expense', categoryId: 'food',   icon: 'Utensils' },
  { id: 't3', label: 'ລົດເມ/ຕຸກໆ',     amount: 10000, type: 'expense', categoryId: 'trans',  icon: 'Car' },
  { id: 't4', label: 'Netflix',         amount: 70000, type: 'expense', categoryId: 'enter',  icon: 'Film' },
];

const todayISO = () => new Date().toISOString().slice(0,10);
const daysAgo = (n) => {
  const d = new Date();
  d.setDate(d.getDate() - n);
  return d.toISOString().slice(0,10);
};

const STORAGE_KEY = 'cream-budget-lao-v1';

// ====== APP ======
export default function App() {
  const [wallets, setWallets] = useState(DEFAULT_WALLETS);
  const [categories, setCategories] = useState(DEFAULT_CATEGORIES);
  const [templates, setTemplates] = useState(DEFAULT_TEMPLATES);
  const [transactions, setTransactions] = useState([]);
  const [dateFrom, setDateFrom] = useState(daysAgo(29));
  const [dateTo, setDateTo] = useState(todayISO());
  const [activeTab, setActiveTab] = useState('heatmap');
  const [showAddTxn, setShowAddTxn] = useState(false);
  const [showAddWallet, setShowAddWallet] = useState(false);
  const [showAddTemplate, setShowAddTemplate] = useState(false);
  const [editingTxn, setEditingTxn] = useState(null);
  const [loaded, setLoaded] = useState(false);

  // Load persisted state
  useEffect(() => {
    (async () => {
      try {
        const res = await window.storage.get(STORAGE_KEY);
        if (res?.value) {
          const data = JSON.parse(res.value);
          if (data.wallets) setWallets(data.wallets);
          if (data.categories) setCategories(data.categories);
          if (data.templates) setTemplates(data.templates);
          if (data.transactions) setTransactions(data.transactions);
        }
      } catch (e) { /* first time use */ }
      setLoaded(true);
    })();
  }, []);

  // Persist on change
  useEffect(() => {
    if (!loaded) return;
    const save = async () => {
      try {
        await window.storage.set(STORAGE_KEY, JSON.stringify({
          wallets, categories, templates, transactions
        }));
      } catch (e) {}
    };
    save();
  }, [wallets, categories, templates, transactions, loaded]);

  // Filtered transactions by date range
  const filteredTxns = useMemo(() => {
    return transactions.filter(t => t.date >= dateFrom && t.date <= dateTo);
  }, [transactions, dateFrom, dateTo]);

  const stats = useMemo(() => {
    let income = 0, expense = 0;
    filteredTxns.forEach(t => {
      const amt = toBaseTHB(t.amount, t.currency || 'THB');
      if (t.type === 'income') income += amt;
      else expense += amt;
    });
    return { income, expense, net: income - expense, count: filteredTxns.length };
  }, [filteredTxns]);

  const totalNetWorth = useMemo(() => {
    return wallets.reduce((sum, w) => sum + toBaseTHB(w.balance, w.currency), 0);
  }, [wallets]);

  // ====== Handlers ======
  const recordTransaction = (txn) => {
    const id = 'tx_' + Date.now() + '_' + Math.random().toString(36).slice(2,7);
    const finalCat = txn.categoryId || autoCategorize(txn.description || '', categories);
    const newTxn = { ...txn, id, categoryId: finalCat };
    setTransactions(prev => [newTxn, ...prev]);
    // Update wallet balance
    setWallets(prev => prev.map(w => {
      if (w.id !== txn.walletId) return w;
      const delta = txn.type === 'income' ? txn.amount : -txn.amount;
      return { ...w, balance: w.balance + delta };
    }));
  };

  const useTemplate = (tpl) => {
    const defaultWallet = wallets[0];
    if (!defaultWallet) { alert('ກະລຸນາເພີ່ມກະເປົາກ່ອນ'); return; }
    recordTransaction({
      amount: tpl.amount,
      type: tpl.type,
      walletId: defaultWallet.id,
      currency: defaultWallet.currency,
      categoryId: tpl.categoryId,
      description: tpl.label,
      date: todayISO(),
    });
  };

  const deleteTxn = (id) => {
    const txn = transactions.find(t => t.id === id);
    if (!txn) return;
    setTransactions(prev => prev.filter(t => t.id !== id));
    setWallets(prev => prev.map(w => {
      if (w.id !== txn.walletId) return w;
      const delta = txn.type === 'income' ? -txn.amount : txn.amount;
      return { ...w, balance: w.balance + delta };
    }));
  };

  const addWallet = (w) => setWallets(prev => [...prev, { ...w, id: 'w_' + Date.now() }]);
  const removeWallet = (id) => setWallets(prev => prev.filter(w => w.id !== id));

  const addTemplate = (t) => setTemplates(prev => [...prev, { ...t, id: 't_' + Date.now() }]);
  const removeTemplate = (id) => setTemplates(prev => prev.filter(t => t.id !== id));

  // ====== Quick date range presets ======
  const presets = [
    { label: 'ມື້ນີ້', from: todayISO(), to: todayISO() },
    { label: '7 ມື້',  from: daysAgo(6), to: todayISO() },
    { label: '30 ມື້', from: daysAgo(29), to: todayISO() },
    { label: 'ເດືອນນີ້', from: new Date(new Date().getFullYear(), new Date().getMonth(), 1).toISOString().slice(0,10), to: todayISO() },
    { label: 'ປີນີ້',  from: `${new Date().getFullYear()}-01-01`, to: todayISO() },
  ];

  return (
    <div className="app-root grain">
      <style>{STYLES}</style>

      <div className="max-w-6xl mx-auto px-5 md:px-8 py-8 md:py-12">
        {/* ===== HEADER ===== */}
        <header className="flex items-end justify-between mb-10 fade-in">
          <div>
            <div className="text-xs uppercase tracking-[0.25em]" style={{ color: 'var(--ink-mute)' }}>
              Personal Finance · 2026
            </div>
            <h1 className="serif text-5xl md:text-6xl mt-2" style={{ color: 'var(--ink)' }}>
              ບັນຊີລາຍຮັບລາຍຈ່າຍ
            </h1>
          </div>
          <button onClick={() => setShowAddTxn(true)}
            className="btn-primary px-5 py-3 rounded-full text-sm font-medium flex items-center gap-2">
            <Plus size={16} /> ບັນທຶກລາຍການ
          </button>
        </header>

        {/* ===== DATE RANGE ===== */}
        <section className="paper-card p-5 md:p-6 mb-8 fade-in">
          <div className="flex flex-col md:flex-row md:items-center md:justify-between gap-4 mb-4">
            <div className="flex items-center gap-2">
              <CalIcon size={16} style={{ color: 'var(--ink-soft)' }} />
              <span className="text-sm font-medium" style={{ color: 'var(--ink-soft)' }}>ໄລຍະເວລາ</span>
            </div>
            <div className="flex flex-wrap gap-2">
              {presets.map(p => {
                const active = dateFrom === p.from && dateTo === p.to;
                return (
                  <button key={p.label}
                    onClick={() => { setDateFrom(p.from); setDateTo(p.to); }}
                    className={`pill px-3 py-1.5 text-xs ${active ? 'pill-active' : ''}`}>
                    {p.label}
                  </button>
                );
              })}
            </div>
          </div>
          <div className="flex flex-col md:flex-row items-stretch md:items-center gap-3">
            <div className="flex-1">
              <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ຈາກ</label>
              <input type="date" value={dateFrom} max={dateTo}
                onChange={e => setDateFrom(e.target.value)}
                className="input-field w-full px-3 py-2.5 text-sm" />
            </div>
            <div className="flex items-center justify-center pt-5 hidden md:block">
              <ArrowRightLeft size={14} style={{ color: 'var(--ink-mute)' }} />
            </div>
            <div className="flex-1">
              <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ຫາ</label>
              <input type="date" value={dateTo} min={dateFrom} max={todayISO()}
                onChange={e => setDateTo(e.target.value)}
                className="input-field w-full px-3 py-2.5 text-sm" />
            </div>
          </div>
        </section>

        {/* ===== SUMMARY ===== */}
        <section className="grid grid-cols-2 md:grid-cols-4 gap-4 mb-10 fade-in">
          <StatCard label="ລາຍຮັບ" value={fmtPrimary(stats.income)} icon={<TrendingUp size={16} />} accent="var(--sage)" />
          <StatCard label="ລາຍຈ່າຍ" value={fmtPrimary(stats.expense)} icon={<TrendingDown size={16} />} accent="var(--terracotta)" />
          <StatCard label="ຍອດຄົງເຫຼືອສຸດທິ" value={fmtPrimary(stats.net)} accent={stats.net >= 0 ? 'var(--sage)' : 'var(--terracotta)'} highlight />
          <StatCard label="ຊັບສິນລວມ" value={fmtPrimary(totalNetWorth)} accent="var(--ink)" />
        </section>

        {/* ===== WALLETS ===== */}
        <section className="mb-10 fade-in">
          <SectionHeader title="ກະເປົາເງິນ" subtitle="Wallets" action={
            <button onClick={() => setShowAddWallet(true)} className="btn-ghost px-3 py-1.5 rounded-full text-xs flex items-center gap-1">
              <Plus size={12} /> ເພີ່ມ
            </button>
          }/>
          <div className="scroll-x flex gap-3 pb-2 -mx-1 px-1">
            {wallets.map(w => (
              <WalletCard key={w.id} wallet={w} onDelete={() => removeWallet(w.id)} />
            ))}
            {wallets.length === 0 && (
              <button onClick={() => setShowAddWallet(true)} className="ghost-card flex-shrink-0 w-64 h-32 flex flex-col items-center justify-center gap-2" style={{ color: 'var(--ink-mute)' }}>
                <Plus size={20} /> <span className="text-sm">ເພີ່ມກະເປົາໃບທຳອິດ</span>
              </button>
            )}
          </div>
        </section>

        {/* ===== QUICK TEMPLATES ===== */}
        <section className="mb-10 fade-in">
          <SectionHeader title="ບັນທຶກໄວ" subtitle="Quick Templates · ກົດເທື່ອດຽວບັນທຶກໄດ້ເລີຍ" action={
            <button onClick={() => setShowAddTemplate(true)} className="btn-ghost px-3 py-1.5 rounded-full text-xs flex items-center gap-1">
              <Plus size={12} /> ເພີ່ມ
            </button>
          }/>
          <div className="grid grid-cols-2 md:grid-cols-4 lg:grid-cols-5 gap-3">
            {templates.map(t => {
              const cat = categories.find(c => c.id === t.categoryId);
              const Icon = ICONS[t.icon] || ICONS[cat?.icon] || Sparkles;
              return (
                <button key={t.id} onClick={() => useTemplate(t)}
                  className="paper-card p-4 text-left hover:shadow-sm transition group relative">
                  <div className="flex items-start justify-between mb-3">
                    <div className="w-10 h-10 rounded-full flex items-center justify-center"
                      style={{ background: (cat?.color || '#9A8B73') + '22', color: cat?.color || '#9A8B73' }}>
                      <Icon size={18} />
                    </div>
                    <button onClick={(e) => { e.stopPropagation(); removeTemplate(t.id); }}
                      className="opacity-0 group-hover:opacity-100 transition" style={{ color: 'var(--ink-mute)' }}>
                      <X size={14} />
                    </button>
                  </div>
                  <div className="text-sm font-medium" style={{ color: 'var(--ink)' }}>{t.label}</div>
                  <div className="mono text-xs mt-1" style={{ color: 'var(--ink-soft)' }}>
                    {t.type === 'expense' ? '−' : '+'}₭{t.amount.toLocaleString()}
                  </div>
                </button>
              );
            })}
            <button onClick={() => setShowAddTemplate(true)}
              className="ghost-card p-4 flex flex-col items-center justify-center min-h-[110px]" style={{ color: 'var(--ink-mute)' }}>
              <Plus size={20} />
              <span className="text-xs mt-1">ເພີ່ມເທມເພລດ</span>
            </button>
          </div>
        </section>

        {/* ===== TABS ===== */}
        <section className="fade-in">
          <div className="flex gap-2 mb-6">
            <TabButton active={activeTab==='heatmap'} onClick={() => setActiveTab('heatmap')} icon={<CalIcon size={14}/>} label="ປະຕິທິນລາຍຈ່າຍ" />
            <TabButton active={activeTab==='analytics'} onClick={() => setActiveTab('analytics')} icon={<BarChart3 size={14}/>} label="ວິເຄາະ" />
            <TabButton active={activeTab==='list'} onClick={() => setActiveTab('list')} icon={<List size={14}/>} label="ລາຍການ" />
          </div>

          {activeTab === 'heatmap' && (
            <CalendarHeatmap transactions={filteredTxns} dateFrom={dateFrom} dateTo={dateTo} />
          )}
          {activeTab === 'analytics' && (
            <Analytics transactions={filteredTxns} categories={categories} />
          )}
          {activeTab === 'list' && (
            <TransactionList
              transactions={filteredTxns}
              categories={categories}
              wallets={wallets}
              onDelete={deleteTxn}
            />
          )}
        </section>

        {/* ===== FOOTER ===== */}
        <footer className="mt-16 pt-8 border-t text-center text-xs" style={{ borderColor: 'var(--cream-line)', color: 'var(--ink-mute)' }}>
          <span className="serif italic text-base">cream.</span> — ບັນທຶກງ່າຍ ເບິ່ງສະບາຍຕາ · ເກັບຂໍ້ມູນອັດຕະໂນມັດ
        </footer>
      </div>

      {/* ===== MODALS ===== */}
      {showAddTxn && (
        <AddTransactionModal
          onClose={() => setShowAddTxn(false)}
          onSave={(t) => { recordTransaction(t); setShowAddTxn(false); }}
          wallets={wallets}
          categories={categories}
        />
      )}
      {showAddWallet && (
        <AddWalletModal
          onClose={() => setShowAddWallet(false)}
          onSave={(w) => { addWallet(w); setShowAddWallet(false); }}
        />
      )}
      {showAddTemplate && (
        <AddTemplateModal
          onClose={() => setShowAddTemplate(false)}
          onSave={(t) => { addTemplate(t); setShowAddTemplate(false); }}
          categories={categories}
        />
      )}
    </div>
  );
}

// ====== COMPONENTS ======

function SectionHeader({ title, subtitle, action }) {
  return (
    <div className="flex items-end justify-between mb-4">
      <div>
        <h2 className="serif text-2xl" style={{ color: 'var(--ink)' }}>{title}</h2>
        <div className="text-xs mt-0.5" style={{ color: 'var(--ink-mute)' }}>{subtitle}</div>
      </div>
      {action}
    </div>
  );
}

function StatCard({ label, value, icon, accent, highlight }) {
  return (
    <div className={`paper-card p-4 md:p-5 ${highlight ? 'md:row-span-1' : ''}`}>
      <div className="flex items-center gap-1.5 text-xs mb-2" style={{ color: 'var(--ink-mute)' }}>
        {icon} {label}
      </div>
      <div className="mono text-xl md:text-2xl font-semibold" style={{ color: accent }}>
        {value}
      </div>
    </div>
  );
}

function TabButton({ active, onClick, icon, label }) {
  return (
    <button onClick={onClick}
      className={`pill px-4 py-2 text-xs md:text-sm flex items-center gap-1.5 ${active ? 'pill-active' : ''}`}>
      {icon} {label}
    </button>
  );
}

function WalletCard({ wallet, onDelete }) {
  const Icon = ICONS[wallet.icon] || Wallet;
  return (
    <div className="paper-card p-4 flex-shrink-0 w-64 relative group">
      <button onClick={onDelete}
        className="absolute top-3 right-3 opacity-0 group-hover:opacity-100 transition" style={{ color: 'var(--ink-mute)' }}>
        <X size={14} />
      </button>
      <div className="flex items-center gap-3 mb-3">
        <div className="w-10 h-10 rounded-full flex items-center justify-center"
          style={{ background: wallet.color + '22', color: wallet.color }}>
          <Icon size={18} />
        </div>
        <div className="flex-1 min-w-0">
          <div className="text-sm font-medium truncate" style={{ color: 'var(--ink)' }}>{wallet.name}</div>
          <div className="text-xs" style={{ color: 'var(--ink-mute)' }}>
            {WALLET_TYPES.find(t => t.id === wallet.type)?.name}
          </div>
        </div>
      </div>
      <div className="mono text-2xl font-semibold" style={{ color: 'var(--ink)' }}>
        {fmtMoney(wallet.balance, wallet.currency)}
      </div>
      <div className="text-xs mt-1" style={{ color: 'var(--ink-mute)' }}>
        {CURRENCIES[wallet.currency]?.name}
      </div>
    </div>
  );
}

// ===== CALENDAR HEATMAP =====
function CalendarHeatmap({ transactions, dateFrom, dateTo }) {
  // Build map: date → total expense in THB
  const dayMap = useMemo(() => {
    const m = {};
    transactions.forEach(t => {
      if (t.type !== 'expense') return;
      const amt = toBaseTHB(t.amount, t.currency || 'THB');
      m[t.date] = (m[t.date] || 0) + amt;
    });
    return m;
  }, [transactions]);

  const values = Object.values(dayMap);
  const maxVal = Math.max(1, ...values);

  // Build grid: weeks × 7 days
  const from = new Date(dateFrom);
  const to = new Date(dateTo);

  // Start from Sunday of the first week
  const gridStart = new Date(from);
  gridStart.setDate(gridStart.getDate() - gridStart.getDay());

  // End at Saturday of the last week
  const gridEnd = new Date(to);
  gridEnd.setDate(gridEnd.getDate() + (6 - gridEnd.getDay()));

  const days = [];
  const d = new Date(gridStart);
  while (d <= gridEnd) {
    days.push(new Date(d));
    d.setDate(d.getDate() + 1);
  }

  const weeks = [];
  for (let i = 0; i < days.length; i += 7) {
    weeks.push(days.slice(i, i + 7));
  }

  const getColor = (val) => {
    if (!val) return 'var(--cream-deep)';
    const intensity = val / maxVal;
    if (intensity < 0.2) return '#E3CDB3';
    if (intensity < 0.4) return '#D9A985';
    if (intensity < 0.6) return '#C97B5A';
    if (intensity < 0.85) return '#B85C3C';
    return '#8E3F22';
  };

  const totalExpense = values.reduce((a,b) => a + b, 0);
  const avgPerDay = totalExpense / Math.max(1, days.filter(d => d >= from && d <= to).length);
  const highest = Object.entries(dayMap).sort((a,b) => b[1] - a[1])[0];

  return (
    <div className="paper-card p-5 md:p-7">
      <div className="grid md:grid-cols-3 gap-4 mb-6">
        <div>
          <div className="text-xs mb-1" style={{ color: 'var(--ink-mute)' }}>ສະເລ່ຍຕໍ່ມື້</div>
          <div className="mono text-xl font-semibold" style={{ color: 'var(--ink)' }}>{fmtPrimary(avgPerDay)}</div>
        </div>
        <div>
          <div className="text-xs mb-1" style={{ color: 'var(--ink-mute)' }}>ມື້ໃຊ້ເງິນຫຼາຍສຸດ</div>
          <div className="mono text-xl font-semibold" style={{ color: 'var(--terracotta)' }}>
            {highest ? fmtPrimary(highest[1]) : '—'}
          </div>
          <div className="text-xs mt-0.5" style={{ color: 'var(--ink-mute)' }}>
            {highest ? new Date(highest[0]).toLocaleDateString('lo-LA', { day:'numeric', month:'short' }) : ''}
          </div>
        </div>
        <div>
          <div className="text-xs mb-1" style={{ color: 'var(--ink-mute)' }}>ມື້ທີ່ບັນທຶກແລ້ວ</div>
          <div className="mono text-xl font-semibold" style={{ color: 'var(--ink)' }}>
            {Object.keys(dayMap).length} <span className="text-sm" style={{ color: 'var(--ink-mute)' }}>ມື້</span>
          </div>
        </div>
      </div>

      <div className="overflow-x-auto">
        <div className="inline-block min-w-full">
          {/* Day labels */}
          <div className="flex gap-1 mb-1 pl-8">
            {weeks.map((_, i) => null)}
          </div>
          <div className="flex gap-1">
            <div className="flex flex-col gap-1 pr-2 text-xs justify-around" style={{ color: 'var(--ink-mute)' }}>
              {['ອາ','ຈ','ອ','ພ','ພຫ','ສຸ','ສ'].map((d,i) => (
                <div key={i} className="h-4 leading-4 text-[10px]">{i % 2 === 1 ? d : ''}</div>
              ))}
            </div>
            <div className="flex gap-1">
              {weeks.map((week, wi) => (
                <div key={wi} className="flex flex-col gap-1">
                  {week.map((day, di) => {
                    const dateStr = day.toISOString().slice(0,10);
                    const inRange = day >= from && day <= to;
                    const val = dayMap[dateStr] || 0;
                    const isToday = dateStr === todayISO();
                    return (
                      <div key={di}
                        title={`${day.toLocaleDateString('lo-LA')} — ${fmtPrimary(val)}`}
                        className="heatmap-cell"
                        style={{
                          width: 16, height: 16, borderRadius: 3,
                          background: inRange ? getColor(val) : 'transparent',
                          border: isToday ? '1.5px solid var(--ink)' : 'none',
                          opacity: inRange ? 1 : 0.3,
                        }} />
                    );
                  })}
                </div>
              ))}
            </div>
          </div>
        </div>
      </div>

      <div className="flex items-center justify-between mt-5 text-xs" style={{ color: 'var(--ink-mute)' }}>
        <span>ໜ້ອຍ</span>
        <div className="flex gap-1">
          {['var(--cream-deep)','#E3CDB3','#D9A985','#C97B5A','#B85C3C','#8E3F22'].map((c,i) => (
            <div key={i} style={{ width: 14, height: 14, background: c, borderRadius: 3 }} />
          ))}
        </div>
        <span>ຫຼາຍ</span>
      </div>
    </div>
  );
}

// ===== ANALYTICS =====
function Analytics({ transactions, categories }) {
  const expensesByCat = useMemo(() => {
    const m = {};
    transactions.forEach(t => {
      if (t.type !== 'expense') return;
      const amt = toBaseTHB(t.amount, t.currency || 'THB');
      m[t.categoryId] = (m[t.categoryId] || 0) + amt;
    });
    return Object.entries(m).map(([catId, value]) => {
      const cat = categories.find(c => c.id === catId);
      return { name: cat?.name || 'ອື່ນໆ', value, color: cat?.color || '#9A8B73' };
    }).sort((a,b) => b.value - a.value);
  }, [transactions, categories]);

  const dailyData = useMemo(() => {
    const m = {};
    transactions.forEach(t => {
      const amt = toBaseTHB(t.amount, t.currency || 'THB');
      if (!m[t.date]) m[t.date] = { date: t.date, income: 0, expense: 0 };
      if (t.type === 'income') m[t.date].income += amt;
      else m[t.date].expense += amt;
    });
    return Object.values(m).sort((a,b) => a.date.localeCompare(b.date)).map(d => ({
      ...d,
      label: new Date(d.date).toLocaleDateString('th-TH', { day:'numeric', month:'short' }),
    }));
  }, [transactions]);

  const empty = transactions.length === 0;
  const totalExp = expensesByCat.reduce((s,c) => s + c.value, 0);

  if (empty) {
    return (
      <div className="paper-card p-10 text-center" style={{ color: 'var(--ink-mute)' }}>
        <BarChart3 size={32} className="mx-auto mb-3 opacity-50" />
        <p className="text-sm">ຍັງບໍ່ມີຂໍ້ມູນໃນໄລຍະທີ່ເລືອກ</p>
        <p className="text-xs mt-1">ລອງບັນທຶກລາຍການທຳອິດເບິ່ງ</p>
      </div>
    );
  }

  return (
    <div className="grid md:grid-cols-2 gap-5">
      <div className="paper-card p-5">
        <h3 className="serif text-xl mb-1">ສັດສ່ວນລາຍຈ່າຍ</h3>
        <p className="text-xs mb-4" style={{ color: 'var(--ink-mute)' }}>By Category</p>
        <ResponsiveContainer width="100%" height={240}>
          <PieChart>
            <Pie data={expensesByCat} dataKey="value" nameKey="name" innerRadius={55} outerRadius={95} paddingAngle={2}>
              {expensesByCat.map((entry, i) => (
                <Cell key={i} fill={entry.color} stroke="var(--cream-paper)" strokeWidth={2} />
              ))}
            </Pie>
            <Tooltip
              contentStyle={{ background: 'var(--cream-base)', border: '1px solid var(--cream-line)', borderRadius: 8, fontSize: 12 }}
              formatter={(v) => fmtPrimary(v)}
            />
          </PieChart>
        </ResponsiveContainer>
        <div className="space-y-2 mt-2">
          {expensesByCat.slice(0,5).map((c, i) => (
            <div key={i} className="flex items-center justify-between text-sm">
              <div className="flex items-center gap-2">
                <div className="w-2.5 h-2.5 rounded-full" style={{ background: c.color }} />
                <span style={{ color: 'var(--ink)' }}>{c.name}</span>
              </div>
              <div className="flex items-center gap-2">
                <span className="mono text-xs" style={{ color: 'var(--ink-mute)' }}>
                  {((c.value / totalExp) * 100).toFixed(0)}%
                </span>
                <span className="mono" style={{ color: 'var(--ink)' }}>{fmtPrimary(c.value)}</span>
              </div>
            </div>
          ))}
        </div>
      </div>

      <div className="paper-card p-5">
        <h3 className="serif text-xl mb-1">ແນວໂນ້ມລາຍວັນ</h3>
        <p className="text-xs mb-4" style={{ color: 'var(--ink-mute)' }}>Income vs Expense</p>
        <ResponsiveContainer width="100%" height={280}>
          <LineChart data={dailyData} margin={{ top: 10, right: 5, left: -10, bottom: 0 }}>
            <CartesianGrid stroke="var(--cream-line)" strokeDasharray="2 4" vertical={false} />
            <XAxis dataKey="label" tick={{ fontSize: 10, fill: 'var(--ink-mute)' }} axisLine={{ stroke: 'var(--cream-line)' }} tickLine={false} />
            <YAxis tick={{ fontSize: 10, fill: 'var(--ink-mute)' }} axisLine={false} tickLine={false} />
            <Tooltip
              contentStyle={{ background: 'var(--cream-base)', border: '1px solid var(--cream-line)', borderRadius: 8, fontSize: 12 }}
              formatter={(v) => fmtPrimary(v)}
            />
            <Line type="monotone" dataKey="income" stroke="var(--sage)" strokeWidth={2} dot={{ r: 3, fill: 'var(--sage)' }} />
            <Line type="monotone" dataKey="expense" stroke="var(--terracotta)" strokeWidth={2} dot={{ r: 3, fill: 'var(--terracotta)' }} />
          </LineChart>
        </ResponsiveContainer>
        <div className="flex justify-center gap-5 text-xs mt-2">
          <div className="flex items-center gap-1.5"><span className="inline-block w-2.5 h-2.5 rounded-full" style={{ background: 'var(--sage)' }}/> ລາຍຮັບ</div>
          <div className="flex items-center gap-1.5"><span className="inline-block w-2.5 h-2.5 rounded-full" style={{ background: 'var(--terracotta)' }}/> ລາຍຈ່າຍ</div>
        </div>
      </div>
    </div>
  );
}

// ===== TRANSACTION LIST =====
function TransactionList({ transactions, categories, wallets, onDelete }) {
  if (transactions.length === 0) {
    return (
      <div className="paper-card p-10 text-center" style={{ color: 'var(--ink-mute)' }}>
        <List size={32} className="mx-auto mb-3 opacity-50" />
        <p className="text-sm">ຍັງບໍ່ມີລາຍການໃນໄລຍະທີ່ເລືອກ</p>
      </div>
    );
  }
  const sorted = [...transactions].sort((a,b) => b.date.localeCompare(a.date) || b.id.localeCompare(a.id));
  // Group by date
  const groups = {};
  sorted.forEach(t => {
    if (!groups[t.date]) groups[t.date] = [];
    groups[t.date].push(t);
  });

  return (
    <div className="space-y-5">
      {Object.entries(groups).map(([date, txns]) => {
        const dayTotal = txns.reduce((s,t) => {
          const amt = toBaseTHB(t.amount, t.currency || 'THB');
          return s + (t.type === 'income' ? amt : -amt);
        }, 0);
        return (
          <div key={date}>
            <div className="flex items-center justify-between mb-2 px-1">
              <div className="text-xs font-medium uppercase tracking-wider" style={{ color: 'var(--ink-mute)' }}>
                {new Date(date).toLocaleDateString('lo-LA', { weekday: 'long', day:'numeric', month:'short' })}
              </div>
              <div className="mono text-xs" style={{ color: dayTotal >= 0 ? 'var(--sage)' : 'var(--terracotta)' }}>
                {dayTotal >= 0 ? '+' : ''}{fmtPrimary(dayTotal)}
              </div>
            </div>
            <div className="paper-card divide-y" style={{ borderColor: 'var(--cream-line)' }}>
              {txns.map(t => {
                const cat = categories.find(c => c.id === t.categoryId);
                const wallet = wallets.find(w => w.id === t.walletId);
                const Icon = ICONS[cat?.icon] || Sparkles;
                return (
                  <div key={t.id} className="flex items-center gap-3 p-4 group" style={{ borderColor: 'var(--cream-line)' }}>
                    <div className="w-10 h-10 rounded-full flex items-center justify-center flex-shrink-0"
                      style={{ background: (cat?.color || '#9A8B73') + '22', color: cat?.color || '#9A8B73' }}>
                      <Icon size={18} />
                    </div>
                    <div className="flex-1 min-w-0">
                      <div className="text-sm font-medium truncate" style={{ color: 'var(--ink)' }}>
                        {t.description || cat?.name || 'ລາຍການ'}
                      </div>
                      <div className="text-xs flex items-center gap-2 mt-0.5" style={{ color: 'var(--ink-mute)' }}>
                        <span>{cat?.name}</span>
                        {wallet && <><span>·</span><span>{wallet.name}</span></>}
                      </div>
                    </div>
                    <div className="mono text-sm font-semibold text-right flex-shrink-0"
                      style={{ color: t.type === 'income' ? 'var(--sage)' : 'var(--ink)' }}>
                      {t.type === 'income' ? '+' : '−'}{fmtMoney(t.amount, t.currency)}
                    </div>
                    <button onClick={() => onDelete(t.id)}
                      className="opacity-0 group-hover:opacity-100 transition" style={{ color: 'var(--ink-mute)' }}>
                      <Trash2 size={14} />
                    </button>
                  </div>
                );
              })}
            </div>
          </div>
        );
      })}
    </div>
  );
}

// ===== MODALS =====
function ModalShell({ title, subtitle, onClose, children }) {
  return (
    <div className="fixed inset-0 modal-backdrop z-50 flex items-center justify-center p-4 fade-in" onClick={onClose}>
      <div className="paper-card w-full max-w-md p-6 max-h-[90vh] overflow-y-auto" onClick={e => e.stopPropagation()}>
        <div className="flex items-start justify-between mb-5">
          <div>
            <h3 className="serif text-2xl" style={{ color: 'var(--ink)' }}>{title}</h3>
            {subtitle && <p className="text-xs mt-0.5" style={{ color: 'var(--ink-mute)' }}>{subtitle}</p>}
          </div>
          <button onClick={onClose} style={{ color: 'var(--ink-mute)' }}><X size={20} /></button>
        </div>
        {children}
      </div>
    </div>
  );
}

function AddTransactionModal({ onClose, onSave, wallets, categories }) {
  const [type, setType] = useState('expense');
  const [amount, setAmount] = useState('');
  const [description, setDescription] = useState('');
  const [walletId, setWalletId] = useState(wallets[0]?.id || '');
  const [categoryId, setCategoryId] = useState('');
  const [date, setDate] = useState(todayISO());
  const [autoSuggested, setAutoSuggested] = useState(null);

  useEffect(() => {
    if (!description.trim() || categoryId) { setAutoSuggested(null); return; }
    const cat = autoCategorize(description, categories);
    setAutoSuggested(cat);
  }, [description, categoryId, categories]);

  const wallet = wallets.find(w => w.id === walletId);
  const finalCat = categoryId || autoSuggested || 'other';

  const handleSave = () => {
    const amt = parseFloat(amount);
    if (!amt || amt <= 0 || !wallet) return;
    onSave({
      amount: amt,
      type,
      walletId,
      currency: wallet.currency,
      categoryId: finalCat,
      description: description.trim(),
      date,
    });
  };

  return (
    <ModalShell title="ບັນທຶກລາຍການ" subtitle="New Transaction" onClose={onClose}>
      <div className="space-y-4">
        <div className="flex gap-2">
          <button onClick={() => setType('expense')}
            className={`pill flex-1 py-2.5 text-sm ${type==='expense' ? 'pill-active' : ''}`}>
            ລາຍຈ່າຍ
          </button>
          <button onClick={() => setType('income')}
            className={`pill flex-1 py-2.5 text-sm ${type==='income' ? 'pill-active' : ''}`}>
            ລາຍຮັບ
          </button>
        </div>

        <div>
          <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ຈຳນວນເງິນ</label>
          <div className="relative">
            <span className="absolute left-3 top-1/2 -translate-y-1/2 mono text-lg" style={{ color: 'var(--ink-soft)' }}>
              {CURRENCIES[wallet?.currency || 'LAK'].symbol}
            </span>
            <input type="number" value={amount} onChange={e => setAmount(e.target.value)}
              autoFocus placeholder="0"
              className="input-field w-full pl-9 pr-3 py-3 text-lg mono" />
          </div>
        </div>

        <div>
          <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ລາຍລະອຽດ</label>
          <input type="text" value={description} onChange={e => setDescription(e.target.value)}
            placeholder="ເຊັ່ນ ກາເຟ Starbucks"
            className="input-field w-full px-3 py-2.5 text-sm" />
          {autoSuggested && !categoryId && (
            <div className="text-xs mt-1.5 flex items-center gap-1" style={{ color: 'var(--ink-soft)' }}>
              <Sparkles size={11} />
              ຈັດເປັນ <strong>{categories.find(c => c.id === autoSuggested)?.name}</strong> ອັດຕະໂນມັດ
            </div>
          )}
        </div>

        <div>
          <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ໝວດໝູ່</label>
          <div className="flex flex-wrap gap-1.5 max-h-32 overflow-y-auto">
            {categories.map(c => {
              const active = finalCat === c.id;
              const Icon = ICONS[c.icon] || Sparkles;
              return (
                <button key={c.id} onClick={() => setCategoryId(c.id)}
                  className={`pill px-2.5 py-1.5 text-xs flex items-center gap-1.5 ${active ? 'pill-active' : ''}`}>
                  <Icon size={12} /> {c.name}
                </button>
              );
            })}
          </div>
        </div>

        <div className="grid grid-cols-2 gap-3">
          <div>
            <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ກະເປົາ</label>
            <select value={walletId} onChange={e => setWalletId(e.target.value)}
              className="input-field w-full px-3 py-2.5 text-sm">
              {wallets.map(w => <option key={w.id} value={w.id}>{w.name}</option>)}
            </select>
          </div>
          <div>
            <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ວັນທີ</label>
            <input type="date" value={date} onChange={e => setDate(e.target.value)}
              max={todayISO()}
              className="input-field w-full px-3 py-2.5 text-sm" />
          </div>
        </div>

        <button onClick={handleSave} disabled={!amount || !walletId}
          className="btn-primary w-full py-3 rounded-full text-sm font-medium mt-2 disabled:opacity-40">
          ບັນທຶກ
        </button>
      </div>
    </ModalShell>
  );
}

function AddWalletModal({ onClose, onSave }) {
  const [name, setName] = useState('');
  const [type, setType] = useState('cash');
  const [currency, setCurrency] = useState('LAK');
  const [balance, setBalance] = useState('');

  const handleSave = () => {
    if (!name.trim()) return;
    const wt = WALLET_TYPES.find(t => t.id === type);
    onSave({
      name: name.trim(),
      type,
      currency,
      balance: parseFloat(balance) || 0,
      color: wt.color,
      icon: wt.icon,
    });
  };

  return (
    <ModalShell title="ເພີ່ມກະເປົາ" subtitle="New Wallet" onClose={onClose}>
      <div className="space-y-4">
        <div>
          <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ຊື່ກະເປົາ</label>
          <input type="text" value={name} onChange={e => setName(e.target.value)}
            autoFocus placeholder="ເຊັ່ນ BCEL, ເງິນເກັບ"
            className="input-field w-full px-3 py-2.5 text-sm" />
        </div>

        <div>
          <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ປະເພດ</label>
          <div className="grid grid-cols-2 gap-2">
            {WALLET_TYPES.map(wt => {
              const Icon = ICONS[wt.icon];
              const active = type === wt.id;
              return (
                <button key={wt.id} onClick={() => setType(wt.id)}
                  className={`pill px-3 py-2.5 text-sm flex items-center gap-2 ${active ? 'pill-active' : ''}`}>
                  <Icon size={14} /> {wt.name}
                </button>
              );
            })}
          </div>
        </div>

        <div className="grid grid-cols-2 gap-3">
          <div>
            <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ສະກຸນເງິນ</label>
            <select value={currency} onChange={e => setCurrency(e.target.value)}
              className="input-field w-full px-3 py-2.5 text-sm">
              {Object.entries(CURRENCIES).map(([k, v]) => (
                <option key={k} value={k}>{v.symbol} {k} — {v.name}</option>
              ))}
            </select>
          </div>
          <div>
            <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ຍອດເລີ່ມຕົ້ນ</label>
            <input type="number" value={balance} onChange={e => setBalance(e.target.value)}
              placeholder="0"
              className="input-field w-full px-3 py-2.5 text-sm mono" />
          </div>
        </div>

        <button onClick={handleSave} disabled={!name.trim()}
          className="btn-primary w-full py-3 rounded-full text-sm font-medium mt-2 disabled:opacity-40">
          ເພີ່ມກະເປົາ
        </button>
      </div>
    </ModalShell>
  );
}

function AddTemplateModal({ onClose, onSave, categories }) {
  const [label, setLabel] = useState('');
  const [amount, setAmount] = useState('');
  const [categoryId, setCategoryId] = useState('food');
  const [type, setType] = useState('expense');

  const handleSave = () => {
    if (!label.trim() || !amount) return;
    const cat = categories.find(c => c.id === categoryId);
    onSave({
      label: label.trim(),
      amount: parseFloat(amount),
      type,
      categoryId,
      icon: cat?.icon || 'Sparkles',
    });
  };

  return (
    <ModalShell title="ເທມເພລດໃໝ່" subtitle="ກົດເທື່ອດຽວບັນທຶກໄດ້ເລີຍ" onClose={onClose}>
      <div className="space-y-4">
        <div className="flex gap-2">
          <button onClick={() => setType('expense')}
            className={`pill flex-1 py-2 text-sm ${type==='expense' ? 'pill-active' : ''}`}>ລາຍຈ່າຍ</button>
          <button onClick={() => setType('income')}
            className={`pill flex-1 py-2 text-sm ${type==='income' ? 'pill-active' : ''}`}>ລາຍຮັບ</button>
        </div>

        <div>
          <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ຊື່</label>
          <input type="text" value={label} onChange={e => setLabel(e.target.value)}
            autoFocus placeholder="ເຊັ່ນ ກາເຟຕອນເຊົ້າ"
            className="input-field w-full px-3 py-2.5 text-sm" />
        </div>

        <div>
          <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ຈຳນວນເງິນ (ກີບ)</label>
          <input type="number" value={amount} onChange={e => setAmount(e.target.value)}
            placeholder="0"
            className="input-field w-full px-3 py-2.5 text-sm mono" />
        </div>

        <div>
          <label className="text-xs block mb-1.5" style={{ color: 'var(--ink-mute)' }}>ໝວດໝູ່</label>
          <div className="flex flex-wrap gap-1.5">
            {categories.map(c => {
              const Icon = ICONS[c.icon] || Sparkles;
              const active = categoryId === c.id;
              return (
                <button key={c.id} onClick={() => setCategoryId(c.id)}
                  className={`pill px-2.5 py-1.5 text-xs flex items-center gap-1.5 ${active ? 'pill-active' : ''}`}>
                  <Icon size={12} /> {c.name}
                </button>
              );
            })}
          </div>
        </div>

        <button onClick={handleSave} disabled={!label.trim() || !amount}
          className="btn-primary w-full py-3 rounded-full text-sm font-medium mt-2 disabled:opacity-40">
          ເພີ່ມເທມເພລດ
        </button>
      </div>
    </ModalShell>
  );
}
