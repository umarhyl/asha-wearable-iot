interface CardHeaderProps {
  title: string;
  description?: string;
  aside?: React.ReactNode;
}

export function CardHeader({ title, description, aside }: CardHeaderProps) {
  return (
    <div className="flex flex-wrap items-start justify-between gap-x-4 gap-y-2 border-b border-[var(--line)] pb-3">
      <div className="min-w-0">
        <h3 className="text-sm font-semibold text-[var(--ink)]">{title}</h3>
        {description && <p className="mt-0.5 text-xs text-[var(--ink-3)]">{description}</p>}
      </div>
      {aside}
    </div>
  );
}

export function EmptyNote({ title, hint }: { title: string; hint: string }) {
  return (
    <div className="asha-well flex h-full min-h-40 flex-col items-center justify-center rounded-lg p-4 text-center">
      <p className="text-xs font-semibold text-[var(--ink-2)]">{title}</p>
      <p className="mt-1 max-w-xs text-xs text-[var(--ink-3)]">{hint}</p>
    </div>
  );
}
